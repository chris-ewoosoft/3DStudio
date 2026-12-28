project(vtkDentalSupport)

set(KIT ${PROJECT_NAME})

set(${KIT}_EXPORT_DIRECTIVE "VTK_DENTAL_SUPPORT_EXPORT")

set(${KIT}_INCLUDE_DIRECTORIES
  )

set(${KIT}_SRCS
  vtkDentalAtomicFileWriter.cxx
  vtkDentalAtomicFileWriter.h
  vtkDentalCoordinateService.cxx
  vtkDentalCoordinateService.h
  vtkDentalJsonFileIO.cxx
  vtkDentalJsonFileIO.h
  vtkDentalJsonFields.h
  )

#-----------------------------------------------------------------------------
SlicerMacroBuildModuleLogic(
  NAME ${KIT}
  EXPORT_DIRECTIVE ${${KIT}_EXPORT_DIRECTIVE}
  INCLUDE_DIRECTORIES ${${KIT}_INCLUDE_DIRECTORIES}
  SRCS ${${KIT}_SRCS}
  TARGET_LIBRARIES ${${KIT}_TARGET_LIBRARIES}
  )

if(BUILD_TESTING)
  add_subdirectory(Testing)
endif()