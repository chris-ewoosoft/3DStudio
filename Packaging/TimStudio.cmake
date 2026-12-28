set(TimStudioDental3D_CPACK_PACKAGE_NAME "TimStudioDental3D")
set(TimStudioDental3D_CPACK_PACKAGE_INSTALL_DIRECTORY "TimStudio Dental 3D 0.1.0")
set(Slicer_CPACK_PACKAGE_VENDOR "${Slicer_ORGANIZATION_NAME}")

# Internal release configuration (T033): CPack metadata, NSIS generator on
# Windows and the post-package Open Inventor dependency check.
include("${CMAKE_CURRENT_LIST_DIR}/InternalRelease.cmake")
