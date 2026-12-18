add_executable(Tests)

target_sources(Tests PRIVATE
        test.cpp
)

target_link_libraries(Tests PRIVATE Engine)