# TimStudio Dental 3D - DentalCore extension.
# Standalone Slicer extension providing the C++ logic libraries for
# Phase 3 (T010-T013): coordinate service, DICOM series validation,
# MPR/volume rendering controllers.
#
# Registered as an extension source directory from the repository root
# CMakeLists.txt via Slicer_EXTENSION_SOURCE_DIRS.

cmake_minimum_required(VERSION 3.28.0)

project(DentalCore)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Extension metadata (used by Slicer extension manager / CPack).
set(DentalCore_DESCRIPTION "TimStudio Dental 3D core C++ logic libraries")
set(DentalCore_URL "https://github.com/timstudio/TimStudio")
set(DentalCore_CONTRIBUTORS "TimStudio")
set(DentalCore_LICENSES "BSD")

add_subdirectory(Libraries)
add_subdirectory(Modules)