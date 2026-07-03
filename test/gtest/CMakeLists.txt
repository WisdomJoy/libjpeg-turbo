# CMakeLists.txt for GoogleTest correctness tests and Google Benchmark performance tests
# Supports both scalar and vectorized (RVV) implementations

cmake_minimum_required(VERSION 3.10)

# Enable C++ language support (required for GoogleTest and Google Benchmark)
# For cross-compilation, we need to ensure C++ compiler is properly initialized
if(NOT CMAKE_CXX_COMPILER)
    # Try to find C++ compiler from toolchain or environment
    enable_language(CXX)
else()
    # If compiler is already set (e.g., by toolchain file), just enable the language
    enable_language(CXX OPTIONAL)
endif()

# Enable ASM language support (required for RVV SIMD .S files)
# Always enable it, but only use it when BUILD_VERSION=native
enable_language(ASM)

# Verify C++ compiler is available
if(NOT CMAKE_CXX_COMPILER)
    message(FATAL_ERROR "C++ compiler not found. Please ensure your toolchain file sets CMAKE_CXX_COMPILER.")
endif()

# Verify the compiler executable exists
if(NOT EXISTS "${CMAKE_CXX_COMPILER}")
    message(FATAL_ERROR "C++ compiler executable not found: ${CMAKE_CXX_COMPILER}")
endif()

message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ compiler ID: ${CMAKE_CXX_COMPILER_ID}")

# Ensure compiler version is set properly (empty or "." can cause issues)
if(NOT CMAKE_CXX_COMPILER_VERSION OR CMAKE_CXX_COMPILER_VERSION STREQUAL "" OR CMAKE_CXX_COMPILER_VERSION STREQUAL ".")
    # Try to extract version from compiler path or set a default
    if(CMAKE_CXX_COMPILER MATCHES "gcc|g\\+\\+")
        # For GCC, try to run compiler to get version
        execute_process(
            COMMAND ${CMAKE_CXX_COMPILER} --version
            OUTPUT_VARIABLE COMPILER_VERSION_OUTPUT
            ERROR_VARIABLE COMPILER_VERSION_ERROR
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(COMPILER_VERSION_OUTPUT MATCHES "([0-9]+\\.[0-9]+\\.[0-9]+)")
            set(CMAKE_CXX_COMPILER_VERSION ${CMAKE_MATCH_1} CACHE STRING "" FORCE)
        else()
            set(CMAKE_CXX_COMPILER_VERSION "15.1.0" CACHE STRING "" FORCE)
        endif()
    else()
        # Default version if we can't detect
        set(CMAKE_CXX_COMPILER_VERSION "1.0" CACHE STRING "" FORCE)
    endif()
endif()

message(STATUS "C++ compiler version: ${CMAKE_CXX_COMPILER_VERSION}")

# Set C++ standard explicitly (required for GoogleTest and Google Benchmark)
set(CMAKE_CXX_STANDARD 11 CACHE STRING "C++ standard to use")
set(CMAKE_CXX_STANDARD_REQUIRED ON CACHE BOOL "Require C++ standard")
set(CMAKE_CXX_EXTENSIONS OFF CACHE BOOL "Disable compiler-specific extensions")

# For cross-compilation, set compiler features manually if not detected
# This helps avoid "No known features for CXX compiler" errors
if(CMAKE_CROSSCOMPILING)
    # Set compiler features for C++11 standard
    if(NOT DEFINED CMAKE_CXX_COMPILER_FEATURES OR CMAKE_CXX_COMPILER_FEATURES STREQUAL "")
        set(CMAKE_CXX_COMPILER_FEATURES 
            "cxx_std_11;cxx_alias_templates;cxx_auto_type;cxx_constexpr;cxx_decltype;cxx_default_function_template_args;cxx_defaulted_functions;cxx_deleted_functions;cxx_explicit_conversions;cxx_extern_templates;cxx_func_identifier;cxx_lambdas;cxx_local_type_template_args;cxx_long_long_type;cxx_nullptr;cxx_range_for;cxx_raw_string_literals;cxx_right_angle_brackets;cxx_rvalue_references;cxx_sizeof_member;cxx_static_assert;cxx_template_template_parameters;cxx_trailing_return_types;cxx_unicode_literals;cxx_uniform_initialization;cxx_variadic_macros;cxx_variadic_templates"
            CACHE STRING "C++ compiler features" FORCE)
    endif()
    # Set compiler ID if not detected
    if(NOT CMAKE_CXX_COMPILER_ID)
        if(CMAKE_CXX_COMPILER MATCHES "gcc|g\\+\\+")
            set(CMAKE_CXX_COMPILER_ID "GNU" CACHE STRING "C++ compiler ID" FORCE)
        elseif(CMAKE_CXX_COMPILER MATCHES "clang|clang\\+\\+")
            set(CMAKE_CXX_COMPILER_ID "Clang" CACHE STRING "C++ compiler ID" FORCE)
        endif()
    endif()
endif()

# Use Git submodules for GoogleTest and Google Benchmark (like VecIntrinBench)
# Run 'git submodule update --init --recursive' to initialize submodules if needed

# Add GoogleTest submodule
# Use binary directory explicitly to avoid CMake error when adding out-of-tree subdirectories
# Set options for GoogleTest to handle cross-compilation better
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(gtest_build_samples OFF CACHE BOOL "" FORCE)
set(gtest_build_tests OFF CACHE BOOL "" FORCE)
set(gtest_build_python_tests OFF CACHE BOOL "" FORCE)

# For cross-compilation, ensure compiler version is set
# DO NOT set CMAKE_CXX_COMPILER_FORCED as it prevents feature detection
# Instead, ensure the compiler version is properly detected
if(CMAKE_CROSSCOMPILING)
    # Only set compiler works if we can verify it actually works
    # Do not force it, as that can break feature detection
    if(NOT CMAKE_CXX_COMPILER_VERSION OR CMAKE_CXX_COMPILER_VERSION STREQUAL "" OR CMAKE_CXX_COMPILER_VERSION STREQUAL ".")
        # If version is still empty, try to get it from compiler
        execute_process(
            COMMAND ${CMAKE_CXX_COMPILER} -dumpversion
            OUTPUT_VARIABLE COMPILER_VERSION
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(COMPILER_VERSION)
            set(CMAKE_CXX_COMPILER_VERSION ${COMPILER_VERSION} CACHE STRING "" FORCE)
        endif()
    endif()
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/3rdparty/googletest/CMakeLists.txt")
    message(STATUS "Using GoogleTest from Git submodule (3rdparty/googletest)")
    add_subdirectory(${CMAKE_SOURCE_DIR}/3rdparty/googletest ${CMAKE_BINARY_DIR}/3rdparty/googletest)
else()
    message(FATAL_ERROR "GoogleTest submodule not found at 3rdparty/googletest. "
        "Please run: git submodule update --init --recursive")
endif()

# Add Google Benchmark submodule
if(EXISTS "${CMAKE_SOURCE_DIR}/3rdparty/benchmark/CMakeLists.txt")
    message(STATUS "Using Google Benchmark from Git submodule (3rdparty/benchmark)")
    add_subdirectory(${CMAKE_SOURCE_DIR}/3rdparty/benchmark ${CMAKE_BINARY_DIR}/3rdparty/benchmark)
else()
    message(FATAL_ERROR "Google Benchmark submodule not found at 3rdparty/benchmark. "
        "Please run: git submodule update --init --recursive")
endif()

# Include GoogleTest module
include(GoogleTest)

# Determine which adapter to use based on BUILD_VERSION
# BUILD_VERSION can be: "scalar" or "native" (for vectorized)
if(NOT DEFINED BUILD_VERSION)
    # Default to scalar if not specified
    set(BUILD_VERSION "scalar" CACHE STRING "Build version: scalar or native")
endif()

message(STATUS "BUILD_VERSION = ${BUILD_VERSION}")

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/simd
    ${CMAKE_SOURCE_DIR}/simd/rvv
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../gtest_test
    ${CMAKE_CURRENT_SOURCE_DIR}/../gtest_perf
    ${CMAKE_CURRENT_SOURCE_DIR}/adapters/${BUILD_VERSION}
)

# Determine adapter directory
if(BUILD_VERSION STREQUAL "scalar")
    set(ADAPTER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/adapters/scalar")
    message(STATUS "Using scalar adapters")
elseif(BUILD_VERSION STREQUAL "native")
    # For native, check TARGET_ARCH to determine SIMD type
    if(NOT DEFINED TARGET_ARCH)
        set(TARGET_ARCH "riscv" CACHE STRING "Target architecture: riscv, arm, x86")
    endif()
    
    if(TARGET_ARCH STREQUAL "riscv" OR TARGET_ARCH STREQUAL "riscv64")
        set(ADAPTER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/adapters/rvv")
        message(STATUS "Using RVV adapters for RISC-V")
    else()
        message(FATAL_ERROR "Unsupported TARGET_ARCH for native build: ${TARGET_ARCH}")
    endif()
else()
    message(FATAL_ERROR "Unsupported BUILD_VERSION: ${BUILD_VERSION}. Use 'scalar' or 'native'")
endif()

# Collect adapter source files
if(EXISTS "${ADAPTER_DIR}")
    file(GLOB ADAPTER_SOURCES "${ADAPTER_DIR}/*.cpp")
    message(STATUS "Found adapter files: ${ADAPTER_SOURCES}")
else()
    message(FATAL_ERROR "Adapter directory does not exist: ${ADAPTER_DIR}")
endif()

# Create adapter library
if(ADAPTER_SOURCES)
    add_library(test_adapters STATIC ${ADAPTER_SOURCES})
    
    # Include directories for adapters
    target_include_directories(test_adapters PRIVATE
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/simd
        ${CMAKE_SOURCE_DIR}/simd/rvv
        ${CMAKE_SOURCE_DIR}/src
    )
    
    # For RVV version: link to simd/rvv source files to get migrated functions
    if(BUILD_VERSION STREQUAL "native" AND (TARGET_ARCH STREQUAL "riscv" OR TARGET_ARCH STREQUAL "riscv64"))
        # Get RVV source files from simd/rvv directory
        file(GLOB RVV_SOURCES 
            "${CMAKE_SOURCE_DIR}/simd/rvv/*.c"
            "${CMAKE_SOURCE_DIR}/simd/rvv/*.S"
        )
        # Filter out files that shouldn't be compiled directly:
        # - jsimdcpu.c: already part of main library
        # - jccolext-rvv.c: included by jccolor-rvv.c
        # - jdcolext-rvv.c: included by jdcolor-rvv.c
        # - jdmrgext-rvv.c: included by jdmerge-rvv.c
        # - jcgryext-rvv.c: included by jcgray-rvv.c
        list(FILTER RVV_SOURCES EXCLUDE REGEX "jsimdcpu\\.c$")
        list(FILTER RVV_SOURCES EXCLUDE REGEX "jccolext-rvv\\.c$")
        list(FILTER RVV_SOURCES EXCLUDE REGEX "jdcolext-rvv\\.c$")
        list(FILTER RVV_SOURCES EXCLUDE REGEX "jdmrgext-rvv\\.c$")
        list(FILTER RVV_SOURCES EXCLUDE REGEX "jcgryext-rvv\\.c$")
        
        # Add RVV sources to adapter library
        target_sources(test_adapters PRIVATE ${RVV_SOURCES})
        
        # Set compile options for RVV (for both C and ASM files)
        target_compile_options(test_adapters PRIVATE 
            $<$<COMPILE_LANGUAGE:C>:-march=rv64gcv>
            $<$<COMPILE_LANGUAGE:CXX>:-march=rv64gcv>
            $<$<COMPILE_LANGUAGE:ASM>:-march=rv64gcv>
        )
        
        message(STATUS "Added migrated RVV sources from simd/rvv/ to test_adapters")
    endif()
    
    # Link libjpeg-turbo (needed for type definitions)
    # Note: We link to the library to get type definitions, but we don't actually
    # need to link against it since adapters are self-contained
    # However, we need the include paths for type definitions
    if(TARGET jpeg-static)
        target_link_libraries(test_adapters PRIVATE jpeg-static)
    elseif(TARGET jpeg)
        target_link_libraries(test_adapters PRIVATE jpeg)
    else()
        message(WARNING "libjpeg-turbo library not found. Adapters may not work correctly.")
    endif()
    
    # Ensure the adapter library is built before tests
    add_custom_target(build_test_adapters DEPENDS test_adapters)
    
    message(STATUS "Created test_adapters library with sources: ${ADAPTER_SOURCES}")
endif()

# Collect correctness test files (excluding perf_test.h if it exists)
file(GLOB GTEST_TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/../gtest_test/*.cpp")
list(FILTER GTEST_TEST_FILES EXCLUDE REGEX "perf_test\\.h$")
message(STATUS "Found correctness test files: ${GTEST_TEST_FILES}")

# Create correctness test executables
foreach(TEST_FILE ${GTEST_TEST_FILES})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    
    # Skip perf_test.h if it was included
    if(TEST_NAME STREQUAL "perf_test")
        continue()
    endif()
    
    # Create executable for this correctness test
    add_executable(test_${TEST_NAME} ${TEST_FILE})
    
    # Link libraries
    # Ensure test_adapters is built before this test
    add_dependencies(test_${TEST_NAME} test_adapters)
    target_link_libraries(test_${TEST_NAME} PRIVATE 
        test_adapters
        GTest::gtest_main
    )
    
    # Include directories
    target_include_directories(test_${TEST_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../gtest_test
    )
    
    # Set compile options for RVV if building native version
    if(BUILD_VERSION STREQUAL "native" AND (TARGET_ARCH STREQUAL "riscv" OR TARGET_ARCH STREQUAL "riscv64"))
        target_compile_options(test_${TEST_NAME} PRIVATE -march=rv64gcv)
    endif()
    
    # Register with CTest
    # For cross-compilation, we can't run the test executable to discover tests
    # So we skip test discovery during build configuration
    if(CMAKE_CROSSCOMPILING)
        # In cross-compilation, skip gtest_discover_tests since we can't run the binary
        # The test will be registered later when running on the target platform
        message(STATUS "Skipping test discovery for ${TEST_NAME} (cross-compilation)")
    else()
        # In native builds, use gtest_discover_tests to auto-discover test cases
        gtest_discover_tests(test_${TEST_NAME})
    endif()
    
    message(STATUS "Created correctness test executable: test_${TEST_NAME}")
endforeach()

# Collect performance test files (excluding perf_test.h if it exists)
file(GLOB GTEST_PERF_FILES "${CMAKE_CURRENT_SOURCE_DIR}/../gtest_perf/*.cpp")
list(FILTER GTEST_PERF_FILES EXCLUDE REGEX "perf_test\\.h$")
message(STATUS "Found performance test files: ${GTEST_PERF_FILES}")

# Create performance test executables
foreach(PERF_FILE ${GTEST_PERF_FILES})
    get_filename_component(PERF_NAME ${PERF_FILE} NAME_WE)
    
    # Skip perf_test.h if it was included
    if(PERF_NAME STREQUAL "perf_test")
        continue()
    endif()
    
    # Create executable for this performance test
    add_executable(perf_${PERF_NAME} ${PERF_FILE})
    
    # Link libraries
    # Ensure test_adapters is built before this perf test
    add_dependencies(perf_${PERF_NAME} test_adapters)
    # Use benchmark::benchmark_main to provide main() function
    target_link_libraries(perf_${PERF_NAME} PRIVATE 
        test_adapters
        benchmark::benchmark_main
    )
    
    # Include directories
    target_include_directories(perf_${PERF_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../gtest_perf
    )
    
    # Set compile options for RVV if building native version
    if(BUILD_VERSION STREQUAL "native" AND (TARGET_ARCH STREQUAL "riscv" OR TARGET_ARCH STREQUAL "riscv64"))
        target_compile_options(perf_${PERF_NAME} PRIVATE -march=rv64gcv)
    endif()
    
    message(STATUS "Created performance test executable: perf_${PERF_NAME}")
endforeach()
