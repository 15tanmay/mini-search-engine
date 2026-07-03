cmake_minimum_required(VERSION 3.16)
project(MiniSearchEngine VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── Compiler warnings ────────────────────────────────────────────────────────
if (MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(
        -Wall -Wextra -Wpedantic -Wshadow
        -Wno-unused-parameter
    )
endif()

# ─── Release build optimisations ─────────────────────────────────────────────
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ─── Source files ─────────────────────────────────────────────────────────────
set(ENGINE_SOURCES
    src/Document.cpp
    src/TextNormalizer.cpp
    src/Trie.cpp
    src/Indexer.cpp
    src/Ranker.cpp
    src/QueryParser.cpp
    src/SearchEngine.cpp
    src/Statistics.cpp
    src/IndexSerializer.cpp
)

# ─── Main executable ──────────────────────────────────────────────────────────
add_executable(search_engine
    main.cpp
    ${ENGINE_SOURCES}
)

target_include_directories(search_engine PRIVATE include)

# ─── Test executable ──────────────────────────────────────────────────────────
add_executable(run_tests
    tests/test_main.cpp
    ${ENGINE_SOURCES}
)

target_include_directories(run_tests PRIVATE include)

# ─── Copy documents to build dir ─────────────────────────────────────────────
add_custom_command(TARGET search_engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/documents"
        "$<TARGET_FILE_DIR:search_engine>/documents"
    COMMENT "Copying sample documents to build directory"
)

# ─── Install ──────────────────────────────────────────────────────────────────
install(TARGETS search_engine DESTINATION bin)
install(DIRECTORY documents DESTINATION share/MiniSearchEngine)
