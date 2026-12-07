cmake_minimum_required(VERSION 3.16)
project(logstat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenMP REQUIRED)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(logcore STATIC
    src/io_input.cpp
    src/parser.cpp
    src/stats.cpp
    src/chunker.cpp
    src/topk.cpp
    src/windows.cpp
    src/output_csv.cpp
    src/output_json.cpp
    src/report.cpp
    src/timer.cpp
)
target_include_directories(logcore PUBLIC include)

add_executable(logstat
    src/main.cpp
    src/cli.cpp
    src/engine_seq.cpp
    src/engine_par.cpp
)
target_link_libraries(logstat PRIVATE logcore OpenMP::OpenMP_CXX)

add_executable(omp_check tools/omp_check.cpp)
target_link_libraries(omp_check PRIVATE OpenMP::OpenMP_CXX)

add_executable(loggen tools/loggen.cpp)

enable_testing()cmake_minimum_required(VERSION 3.16)
project(logstat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenMP REQUIRED)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(logcore STATIC
    src/io_input.cpp
    src/parser.cpp
    src/stats.cpp
    src/chunker.cpp
    src/topk.cpp
    src/windows.cpp
    src/output_csv.cpp
    src/output_json.cpp
    src/report.cpp
    src/timer.cpp
)
target_include_directories(logcore PUBLIC include)

add_executable(logstat
    src/main.cpp
    src/cli.cpp
    src/engine_seq.cpp
    src/engine_par.cpp
)
target_link_libraries(logstat PRIVATE logcore OpenMP::OpenMP_CXX)

add_executable(omp_check tools/omp_check.cpp)
target_link_libraries(omp_check PRIVATE OpenMP::OpenMP_CXX)

add_executable(loggen tools/loggen.cpp)

enable_testing()