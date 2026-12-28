# TimStudio Dental 3D - developer tools (not shipped in the runtime package).

option(BUILD_LEGACY_CONVERTER "Build the legacy Open Inventor case converter tool" OFF)

if(BUILD_LEGACY_CONVERTER)
  add_subdirectory(LegacyCaseConverter)
endif()