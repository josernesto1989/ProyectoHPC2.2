cmake_minimum_required(VERSION 3.16)
project(montecarlo_pi_ran2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# En macOS con Apple clang, libomp suele instalarse vía Homebrew.
if(APPLE)
    execute_process(
        COMMAND brew --prefix libomp
        RESULT_VARIABLE BREW_LIBOMP_RESULT
        OUTPUT_VARIABLE BREW_LIBOMP_PREFIX
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(BREW_LIBOMP_RESULT EQUAL 0 AND EXISTS "${BREW_LIBOMP_PREFIX}")
        list(APPEND CMAKE_PREFIX_PATH "${BREW_LIBOMP_PREFIX}")
    endif()
endif()

find_package(OpenMP REQUIRED COMPONENTS CXX)

add_executable(montecarlo_pi
    montecarlo_pi.cpp
    ran2.cpp
)

target_include_directories(montecarlo_pi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(montecarlo_pi PRIVATE -Wall -Wextra -pedantic)
target_link_libraries(montecarlo_pi PRIVATE OpenMP::OpenMP_CXX)
