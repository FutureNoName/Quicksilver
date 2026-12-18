add_executable(Editor)

target_sources(Editor
    PRIVATE
        main.cpp
)

target_link_libraries(Editor PRIVATE Engine)