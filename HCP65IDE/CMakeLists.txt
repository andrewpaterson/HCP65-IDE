# Linux build of the HCP65 IDE (BaseLib + StandardLib + SupportLib + InputLib + WindowLib + X11Lib + VulkanLib +
# VulkanWindowLib + VisualStudioLib + BuildLib + IndexLib + GitLib + ClaudeLib + TemplateLib + the IDE's window sources).
# HCP65IDE shows its window on the X display; HCP65IDERef draws it on WinRefLib's reference screen, in memory,
# for the checks (Checks/IDEChecks.py) to run without a display.  The checks themselves are in
# Checks/IDEChecksAreas, a module for each area: __init__.py, moving.py, renaming.py, introducing.py,
# refactoring.py, navigation.py, usages.py, editor.py, git.py, claude_index.py, building.py, inspections.py,
# debugger.py and other.py.  Checks/IDEImages.py draws the pictures in the IDE's pages with HCP65IDERef the same
# way (the website's build runs it).  Checks/IncludesRun.py runs Optimise #includes over all the repositories
# with it and checks what it changed (IncludesPlan.txt G1).  On Windows Checks/runchecks.py runs IDEChecks.py,
# taking the CRs off the IDE's output.
#
# 64-bit only: there is no 32-bit libX11 installed.  Needs libx11-dev.
#
# From the folder the HCP65-IDE repository and CommonLibraries are in:
#
#   cmake -S HCP65-IDE/HCP65IDE -B build/HCP65IDE -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/HCP65IDE
#   cd HCP65-IDE/HCP65IDE/HCP65IDE && ../../../build/HCP65IDE/HCP65IDE [Project.vcxproj]
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from HCP65IDE.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  HCP65IDE.vcxproj's configurations say which
# main each program has (its Reference configuration the reference screen's), and Reference's rows build WinRefLib
# and no X11Lib.  hcp65build, hcp65index and hcp65mcp are the solution's HCP65Build, HCP65Index and HCP65MCP projects.

cmake_minimum_required(VERSION 3.24)
project(HCP65IDE CXX)


# The HCP65-IDE repository is beside CommonLibraries and HCP65 (Assembler65Lib, and Libc65 for what it builds).
get_filename_component(IDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options(ONLY_64 "${COMMON_DIR}" "${CODAPHELA_ROOT}/HCP65/Libraries" "${IDE_ROOT}/Libraries" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/HCP65IDE.sln"
	PROGRAMS HCP65IDE HCP65Build=hcp65build HCP65Index=hcp65index HCP65MCP=hcp65mcp
	REFERENCE HCP65IDE=HCP65IDERef)
