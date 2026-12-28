# Unit tests for the DentalRegistration library (T029).
set(KIT vtkDentalRegistration)

set(${KIT}_TEST_SRCS
  vtkDentalScanRegistrationTest.cxx
  )

slicerMacroConfigureModuleCxxTestDriver(
  NAME ${KIT}
  SOURCES ${${KIT}_TEST_SRCS}
  TARGET_LIBRARIES ${KIT}
  WITH_VTK_DEBUG_LEAKS_CHECK
  WITH_VTK_ERROR_OUTPUT_CHECK
  )

simple_test(vtkDentalScanRegistrationTest)