cmake_minimum_required(VERSION 3.20)

project(parallel_log_analyzer
        VERSION 0.1.0
        DESCRIPTION "Xu ly va thong ke log he thong (C++17 + OpenMP)"
        LANGUAGES CXX)

# Chuan C++ va che do build
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)            # -std=c++17, khong phai -std=gnu++17
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)    # luu lenh bien dich that (build/compile_commands.json)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Release | Debug" FORCE)
endif()

# Ghi de co mac dinh cua CMake de khop dung co da chot
set(CMAKE_CXX_FLAGS_RELEASE "-O3")
set(CMAKE_CXX_FLAGS_DEBUG   "-O0 -g")

# Tuy chon
option(LOGSTAT_NATIVE      "Bat -march=native (V2, chi do tren may da build)" OFF)
option(LOGSTAT_BUILD_CLI   "Build chuong trinh logstat" ON)
option(LOGSTAT_BUILD_LOGGEN "Build loggen (bo sinh log)" ON)
set(LOGSTAT_SANITIZE "none" CACHE STRING "Sanitizer cho build Debug: none | address | thread")
set_property(CACHE LOGSTAT_SANITIZE PROPERTY STRINGS none address thread)

# MinGW: lien ket tinh runtime GCC/C++ de tranh nap nham DLL cu hon trong PATH.
# OpenMP van dung DLL cua toolchain; libgomp.a co the can cac ham dl* khong co tren Windows.
option(LOGSTAT_STATIC_RUNTIME "Lien ket tinh runtime GCC/C++ (MinGW)" ON)
if(MINGW AND LOGSTAT_STATIC_RUNTIME AND LOGSTAT_SANITIZE STREQUAL "none")
  add_link_options(-static-libgcc -static-libstdc++)
  unset(OpenMP_gomp_LIBRARY CACHE)
  get_filename_component(_LOGSTAT_MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
  find_file(_LOGSTAT_GOMP_IMPORT_LIBRARY
    NAMES libgomp.dll.a
    PATHS "${_LOGSTAT_MINGW_BIN_DIR}/../lib"
    NO_DEFAULT_PATH)
  if(_LOGSTAT_GOMP_IMPORT_LIBRARY)
    set(OpenMP_gomp_LIBRARY "${_LOGSTAT_GOMP_IMPORT_LIBRARY}" CACHE FILEPATH "" FORCE)
  endif()
endif()

find_package(OpenMP REQUIRED)

add_compile_options(-Wall -Wextra -Wpedantic)

if(LOGSTAT_NATIVE)
  add_compile_options($<$<CONFIG:Release>:-march=native>)
endif()

if(LOGSTAT_SANITIZE STREQUAL "address")
  add_compile_options(-fno-omit-frame-pointer -fsanitize=address,undefined)
  add_link_options(-fsanitize=address,undefined)
elseif(LOGSTAT_SANITIZE STREQUAL "thread")
  add_compile_options(-fsanitize=thread)
  add_link_options(-fsanitize=thread)
endif()

# Chuoi co bien dich thuc te, chuong trinh ghi vao summary.json / file benchmark
string(TOUPPER "${CMAKE_BUILD_TYPE}" _cfg)
set(LOGSTAT_COMPILE_FLAGS "-std=c++17 ${CMAKE_CXX_FLAGS_${_cfg}} ${OpenMP_CXX_FLAGS}")
if(LOGSTAT_NATIVE AND _cfg STREQUAL "RELEASE")
  string(APPEND LOGSTAT_COMPILE_FLAGS " -march=native")
endif()
if(NOT LOGSTAT_SANITIZE STREQUAL "none")
  string(APPEND LOGSTAT_COMPILE_FLAGS " -fsanitize=${LOGSTAT_SANITIZE}")
endif()
message(STATUS "LOGSTAT_COMPILE_FLAGS = ${LOGSTAT_COMPILE_FLAGS}")

# logcore: thu vien dung chung cho tuan tu va song song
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
  src/engine_seq.cpp
  src/engine_par.cpp
  src/cli.cpp
)
target_include_directories(logcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(logcore PUBLIC OpenMP::OpenMP_CXX)
target_compile_definitions(logcore PUBLIC
  LOGSTAT_VERSION="${PROJECT_VERSION}"
  LOGSTAT_COMPILE_FLAGS="${LOGSTAT_COMPILE_FLAGS}")

# Chuong trinh
add_executable(omp_check tools/omp_check.cpp)
target_link_libraries(omp_check PRIVATE OpenMP::OpenMP_CXX)

if(LOGSTAT_BUILD_CLI)
  add_executable(logstat src/main.cpp)
  target_link_libraries(logstat PRIVATE logcore)
endif()

# Bo sinh log: phan sinh la thu vien rieng, KHONG phu thuoc logcore (doc lap voi logstat)
add_library(loggencore STATIC tools/loggen_core.cpp)
target_include_directories(loggencore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/tools)
if(LOGSTAT_BUILD_LOGGEN)
  add_executable(loggen tools/loggen.cpp)
  target_link_libraries(loggen PRIVATE loggencore)
endif()

# Kiem thu don vi: moi file tests/unit/test_*.cpp tu dong duoc dua vao
enable_testing()
file(GLOB LOGSTAT_UNIT_TEST_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/test_*.cpp)
add_executable(unit_tests tests/unit/main.cpp ${LOGSTAT_UNIT_TEST_SOURCES})
target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/unit)
target_link_libraries(unit_tests PRIVATE logcore loggencore)
target_compile_definitions(unit_tests PRIVATE
  LOGSTAT_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
add_test(NAME unit_tests COMMAND unit_tests)

# Kiem thu dau-cuoi chuong trinh logstat voi dap an (can Python 3)
find_package(Python3 COMPONENTS Interpreter)
if(LOGSTAT_BUILD_CLI AND Python3_Interpreter_FOUND)
  add_test(NAME cli_e2e
           COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.py --exe $<TARGET_FILE:logstat>)
endif()
