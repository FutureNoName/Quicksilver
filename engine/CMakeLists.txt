add_library(Engine SHARED
        src/quicksilver.cpp
        src/Window.cpp
        include/Window.h
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
pkg_get_variable(PROTOCOLS_DIR wayland-protocols pkgdatadir)

find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)

set(XML ${PROTOCOLS_DIR}/stable/xdg-shell/xdg-shell.xml)
set(OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR})
add_custom_command(
        OUTPUT  ${OUTPUT_DIR}/xdg-shell-client-protocol.h ${OUTPUT_DIR}/xdg-shell-protocol.c
        COMMAND ${WAYLAND_SCANNER} client-header ${XML} ${OUTPUT_DIR}/xdg-shell-client-protocol.h
        COMMAND ${WAYLAND_SCANNER} private-code  ${XML} ${OUTPUT_DIR}/xdg-shell-protocol.c
        DEPENDS ${XML}
        VERBATIM
)

target_sources(Engine PRIVATE
        ${OUTPUT_DIR}/xdg-shell-protocol.c ${OUTPUT_DIR}/xdg-shell-client-protocol.h)

target_include_directories(Engine
        PUBLIC
        include/
        PRIVATE
        ${OUTPUT_DIR}
)

target_link_libraries(Engine PRIVATE PkgConfig::WAYLAND_CLIENT)