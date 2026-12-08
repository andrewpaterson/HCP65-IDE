# Linux build of TestInspectionLib (BaseLib + TestLib + StandardLib + ThreadLib + MicroprocessorLib + AssemblerLib +
# Assembler65Lib + CppCompilerLib + CppCompiler65Lib + VisualStudioLib + BuildLib + IndexLib (its includes checks read
# the workspace) + InspectionLib + TestInspectionLib).
#
# Builds 32-bit (-m32, needs g++-multilib) by default.  Add -DBASELIB_64=ON
# for a 64-bit build, in its own build directory:
#
#   cmake -S HCP65-IDE/Tests/TestInspectionLib -B build/TestInspectionLib64 -DBASELIB_64=ON
#
#   cmake -S HCP65-IDE/Tests/TestInspectionLib -B build/TestInspectionLib -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/TestInspectionLib
#   ctest --test-dir build/TestInspectionLib -V
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from HCP65IDE.sln, the solution it is a project of (codaphela_solution): the libraries its
# GCC-x64 rows build, each one's sources from its .vcxproj, so Visual Studio stays the source of truth.  Building
# re-runs the configure step when the solution or a project changes.  Only the libraries the project references are
# built (REFERENCED).  Test directories can contain .cpp files that are test data, so never glob *.cpp to find
# sources.

cmake_minimum_required(VERSION 3.24)
project(TestInspectionLib CXX)


# This test is in the HCP65-IDE repository (with InspectionLib), which is beside CommonLibraries.
get_filename_component(IDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

# Assembler65Lib and CppCompiler65Lib (the HCP65 compiler's) are in the HCP65 repository, beside CommonLibraries.
set(HCP65_LIBRARIES_DIR "${CODAPHELA_ROOT}/HCP65/Libraries")

codaphela_options("${COMMON_DIR}" "${HCP65_LIBRARIES_DIR}" "${IDE_ROOT}/Libraries")

codaphela_solution("${IDE_ROOT}/HCP65IDE/HCP65IDE.sln" TESTS TestInspectionLib REFERENCED)
