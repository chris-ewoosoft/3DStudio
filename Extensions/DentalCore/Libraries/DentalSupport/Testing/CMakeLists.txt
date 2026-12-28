# Unit tests for the DentalSupport library.
set(KIT vtkDentalSupport)

set(${KIT}_TEST_SRCS
  vtkDentalAtomicFileWriterTest.cxx
  vtkDentalCoordinateServiceTest.cxx
  )

slicerMacroConfigureModuleCxxTestDriver(
  NAME ${KIT}
  SOURCES ${${KIT}_TEST_SRCS}
  TARGET_LIBRARIES ${KIT}
  WITH_VTK_DEBUG_LEAKS_CHECK
  WITH_VTK_ERROR_OUTPUT_CHECK
  )

simple_test(vtkDentalAtomicFileWriterTest)
simple_test(vtkDentalCoordinateServiceTest)