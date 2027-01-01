cmake_minimum_required(VERSION 3.14)
project(decomposition LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Header-only library
add_library(decomp INTERFACE)
target_include_directories(decomp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# Unit tests (Catch2 v3, found via CMAKE_PREFIX_PATH, e.g. `module load catch2/3.16`)
find_package(Catch2 3 REQUIRED)
enable_testing()
add_executable(tests test_coordinate.cpp test_domain.cpp test_processor_grid.cpp test_domain_grid.cpp test_decomposition.cpp test_operation.cpp test_intersection.cpp test_union.cpp)
target_link_libraries(tests PRIVATE decomp Catch2::Catch2WithMain)
target_compile_options(tests PRIVATE -Wall -Wextra)

include(Catch)
catch_discover_tests(tests)

# MPI tests: run under mpiexec with several process counts
find_package(MPI REQUIRED COMPONENTS CXX)
add_executable(tests_mpi test_mpi_main.cpp test_parallel_domain_grid.cpp test_beta_distribution.cpp)
target_link_libraries(tests_mpi PRIVATE decomp Catch2::Catch2 MPI::MPI_CXX)
target_compile_options(tests_mpi PRIVATE -Wall -Wextra)
foreach(np 1 2 4 6)
  add_test(NAME mpi_np${np}
           COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} ${np} $<TARGET_FILE:tests_mpi>)
endforeach()

# API documentation: `cmake --build build --target docs` (needs doxygen)
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
  add_custom_target(docs
    COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating API documentation with Doxygen")
endif()
