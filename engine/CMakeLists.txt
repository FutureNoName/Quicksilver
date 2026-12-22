add_library(Engine SHARED
        src/quicksilver.cpp
        src/Window.cpp
        include/Window.h
        src/WindowHelper.cpp
        include/WindowHelper.h)

target_include_directories(Engine PUBLIC
        include/
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)

target_link_libraries(Engine PRIVATE PkgConfig::WAYLAND_CLIENT)