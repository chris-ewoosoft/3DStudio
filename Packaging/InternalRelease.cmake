# TimStudio Dental 3D - internal release configuration (T033).
#
# Included by Packaging/TimStudio.cmake. Defines:
#  - CPack generator selection (NSIS installer on Windows, TBZ2/TGZ elsewhere)
#  - Product metadata (name, version, vendor, URLs)
#  - A post-package check that fails the release when the packaged tree
#    references Open Inventor runtime files (T033 acceptance criterion).
#
# Usage from the build tree (after the superbuild has produced the app):
#   ctest -R TimStudioInternalReleaseCheck
# or manually:
#   cmake -P Packaging/InternalRelease.cmake -D BUILD_DIR=<Slicer-build>

# -----------------------------------------------------------------------------
# Product metadata
# -----------------------------------------------------------------------------
set(TIMSTUDIO_RELEASE_VERSION "0.1.0" CACHE STRING "TimStudio Dental 3D release version")
set(TIMSTUDIO_RELEASE_CHANNEL "internal" CACHE STRING "Release channel (internal|beta)")

set(CPACK_PACKAGE_NAME "TimStudioDental3D")
set(CPACK_PACKAGE_VENDOR "TimStudio")
set(CPACK_PACKAGE_VERSION "${TIMSTUDIO_RELEASE_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "TimStudio Dental 3D - dental CBCT viewer and implant planning")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_LIST_DIR}/LICENSE.txt")

if(WIN32)
  set(CPACK_GENERATOR "NSIS" CACHE STRING "" FORCE)
  set(CPACK_NSIS_INSTALLER_ICON_CODE "" CACHE STRING "" FORCE)
  set(CPACK_NSIS_DISPLAY_NAME "TimStudio Dental 3D ${TIMSTUDIO_RELEASE_VERSION}")
  set(CPACK_NSIS_PACKAGE_NAME "TimStudio Dental 3D")
else()
  set(CPACK_GENERATOR "TBZ2;TGZ" CACHE STRING "" FORCE)
endif()

# -----------------------------------------------------------------------------
# Open Inventor runtime check (T033): no Open Inventor dependency allowed.
# -----------------------------------------------------------------------------
set(TIMSTUDIO_FORBIDDEN_RUNTIME_PATTERNS
  "OpenInventor"
  "SoWin"
  "SoXt"
  "ivutil"
  "Inventor"
  )

# Script executed by CTest after packaging; scans the install tree for
# forbidden DLL names and imported symbols in the main executable.
set(TIMSTUDIO_OPENINVENTOR_CHECK_SCRIPT
  "${CMAKE_CURRENT_LIST_DIR}/CheckNoOpenInventor.cmake")

if(NOT TARGET TimStudioInternalReleaseCheck)
  add_custom_target(TimStudioInternalReleaseCheck
    COMMAND ${CMAKE_COMMAND}
      -D INSTALL_DIR="${CPACK_PACKAGE_INSTALL_DIRECTORY}"
      -D FORBIDDEN_PATTERNS="${TIMSTUDIO_FORBIDDEN_RUNTIME_PATTERNS}"
      -P "${TIMSTUDIO_OPENINVENTOR_CHECK_SCRIPT}"
    DEPENDS "${TIMSTUDIO_OPENINVENTOR_CHECK_SCRIPT}"
    COMMENT "Checking packaged tree for Open Inventor runtime dependencies"
    VERBATIM)
endif()

message(STATUS "TimStudio internal release: version ${TIMSTUDIO_RELEASE_VERSION} (${TIMSTUDIO_RELEASE_CHANNEL}), generator ${CPACK_GENERATOR}")

# NOTE: the dependency TimStudioInternalReleaseCheck -> ${PROJECT_NAME} is
# added at the end of the root CMakeLists.txt, after the Slicer sources have
# created the main application target.