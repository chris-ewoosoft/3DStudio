# TimStudio Dental 3D - Legacy case converter tool (T008/T009).
#
# Standalone helper that converts legacy Open Inventor case files into the
# TimStudio case format. Built only when BUILD_LEGACY_CONVERTER=ON because it
# is not part of the runtime application package (see Packaging checks).

project(TimStudioLegacyCaseConverter)

set(KIT ${PROJECT_NAME})

set(${KIT}_SRCS
  vtkLegacyCaseReader.cxx
  vtkLegacyCaseReader.h
  vtkLegacyCaseConverter.cxx
  vtkLegacyCaseConverter.h
  )

add_executable(${KIT} ${${KIT}_SRCS})

target_link_libraries(${KIT} PRIVATE
  vtkDentalIO
  )

target_include_directories(${KIT} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})