add_library(Engine SHARED
        src/quicksilver.cpp
        src/Window.cpp
        include/Window.h)

target_include_directories(Engine PUBLIC
        include/
)