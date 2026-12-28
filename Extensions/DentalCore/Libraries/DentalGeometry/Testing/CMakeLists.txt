# Unit tests for the DentalGeometry library (T010).
set(KIT vtkDentalGeometry)

set(${KIT}_TEST_SRCS
  vtkDentalCoordinateServiceTest.cxx
  vtkDentalClearanceTest.cxx
  )

slicerMacroConfigureModuleCxxTestDriver(
  NAME ${KIT}
  SOURCES ${${KIT}_TEST_SRCS}
  TARGET_LIBRARIES ${KIT}
  WITH_VTK_DEBUG_LEAKS_CHECK
  WITH_VTK_ERROR_OUTPUT_CHECK
  )

simple_test(vtkDentalCoordinateServiceTest)
simple_test(vtkDentalClearanceTest)