#!/usr/bin/env sh
set -eu

WOODLAND="${1:-/home/rewine/woodland/build-noeffects/src/woodland}"
WCTL="${2:-/home/rewine/woodland/build-noeffects/src/wctl/wctl}"
CLIENT="${3:-./build/woodland-dde-lock}"
[ -x "$WOODLAND" ] && [ -x "$WCTL" ] && [ -x "$CLIENT" ] || {
    echo "Required woodland, wctl or client binary is missing" >&2
    exit 125
}
export XDG_RUNTIME_DIR="$(mktemp -d)"
export XDG_CONFIG_HOME="$XDG_RUNTIME_DIR/config"
export XDG_DATA_HOME="$XDG_RUNTIME_DIR/data"
export WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_HEADLESS_OUTPUTS=1
export WOODLAND_SHORTCUTD=off
mkdir -p "$XDG_CONFIG_HOME" "$XDG_DATA_HOME"
LOG_DIR="$PWD/build/smoke/lock"
rm -rf "$LOG_DIR" && mkdir -p "$LOG_DIR"
"$WOODLAND" --trace >"$LOG_DIR/compositor.log" 2>&1 &
compositor_pid=$!
client_pid=""
cleanup() {
    [ -n "$client_pid" ] && kill -TERM "$client_pid" 2>/dev/null || true
    [ -n "$client_pid" ] && wait "$client_pid" 2>/dev/null || true
    kill -TERM "$compositor_pid" 2>/dev/null || true
    wait "$compositor_pid" 2>/dev/null || true
    rm -rf "$XDG_RUNTIME_DIR"
}
trap cleanup EXIT INT TERM

i=0
while [ "$i" -lt 100 ]; do
    socket_name="$(find "$XDG_RUNTIME_DIR" -maxdepth 1 -type s -name 'wayland-*' -printf '%f\n' | head -1)"
    [ -n "$socket_name" ] && break
    sleep 0.05
    i=$((i + 1))
done
[ -n "${socket_name:-}" ] || { echo "Wayland socket did not appear" >&2; exit 1; }
export WAYLAND_DISPLAY="$socket_name"
i=0
while [ "$i" -lt 100 ]; do
    SOCK="$(find "$XDG_RUNTIME_DIR" -maxdepth 1 -type s -name 'woodland-*.sock' | head -1)"
    [ -n "$SOCK" ] && break
    sleep 0.05
    i=$((i + 1))
done
[ -n "${SOCK:-}" ] || { echo "wctl socket did not appear" >&2; exit 1; }

QML2_IMPORT_PATH="$PWD/build/qml" \
    "$CLIENT" --smoke-auto-unlock-ms=800 >"$LOG_DIR/client.log" 2>&1 &
client_pid=$!
i=0
while ! grep -q '"event":"locked"' "$LOG_DIR/client.log" 2>/dev/null && [ "$i" -lt 100 ]; do
    if ! kill -0 "$client_pid" 2>/dev/null; then
        echo "Client exited before locking" >&2
        cat "$LOG_DIR/client.log" >&2
        exit 1
    fi
    sleep 0.05
    i=$((i + 1))
done
grep -q '"event":"locked"' "$LOG_DIR/client.log" || {
    echo "Client did not report protocol locked" >&2
    cat "$LOG_DIR/client.log" >&2
    exit 1
}
"$WCTL" -s "$SOCK" get_tree >"$LOG_DIR/get_tree.json"
"$WCTL" -s "$SOCK" get_focus >"$LOG_DIR/get_focus.json"
"$WCTL" -s "$SOCK" dump_scene >"$LOG_DIR/dump_scene.json"

i=0
while kill -0 "$client_pid" 2>/dev/null && [ "$i" -lt 100 ]; do
    sleep 0.05
    i=$((i + 1))
done
set +e
wait "$client_pid"
rc=$?
set -e
client_pid=""
[ "$rc" -eq 0 ] || { echo "Client exit code: $rc" >&2; cat "$LOG_DIR/client.log" >&2; exit 1; }
grep -q '"event":"unlocked"' "$LOG_DIR/client.log" || {
    echo "Client did not report unlock" >&2
    exit 1
}
"$WCTL" -s "$SOCK" self_check >"$LOG_DIR/self_check.json"
grep -q '"ok":true' "$LOG_DIR/self_check.json" || {
    echo "woodland self-check failed" >&2
    exit 1
}
echo "woodland session-lock smoke passed"
