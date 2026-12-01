# Compatibility for distributions that ship private headers but no CMake config.
if(NOT TARGET Qt6::WaylandClientPrivate)
    add_library(Qt6::WaylandClientPrivate INTERFACE IMPORTED)
    set_target_properties(Qt6::WaylandClientPrivate PROPERTIES
        INTERFACE_LINK_LIBRARIES "Qt6::WaylandClient;Qt6::GuiPrivate;Qt6::CorePrivate"
    )
    get_target_property(_qt_wl_inc Qt6::WaylandClient INTERFACE_INCLUDE_DIRECTORIES)
    set(_qt_wl_private_inc "")
    foreach(_inc IN LISTS _qt_wl_inc)
        if(EXISTS "${_inc}/QtWaylandClient")
            get_filename_component(_ver_file "${_inc}/QtWaylandClient/qtwaylandclientversion.h" REALPATH)
            file(STRINGS "${_ver_file}" _ver_lines REGEX "#define QT_WAYLANDCLIENT_VERSION_(MAJOR|MINOR|PATCH)")
            set(_major 6)
            set(_minor 0)
            set(_patch 0)
            foreach(_line IN LISTS _ver_lines)
                if(_line MATCHES "VERSION_MAJOR ([0-9]+)")
                    set(_major "${CMAKE_MATCH_1}")
                elseif(_line MATCHES "VERSION_MINOR ([0-9]+)")
                    set(_minor "${CMAKE_MATCH_1}")
                elseif(_line MATCHES "VERSION_PATCH ([0-9]+)")
                    set(_patch "${CMAKE_MATCH_1}")
                endif()
            endforeach()
            list(APPEND _qt_wl_private_inc
                "${_inc}/QtWaylandClient/${_major}.${_minor}.${_patch}"
                "${_inc}/QtWaylandClient/${_major}.${_minor}.${_patch}/QtWaylandClient"
            )
        endif()
    endforeach()
    set_property(TARGET Qt6::WaylandClientPrivate PROPERTY
        INTERFACE_INCLUDE_DIRECTORIES "${_qt_wl_private_inc}")
endif()
set(Qt6WaylandClientPrivate_FOUND TRUE)
