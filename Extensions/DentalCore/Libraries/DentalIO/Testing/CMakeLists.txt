# Unit tests for the DentalIO library (T018).
set(KIT vtkDentalIO)

set(${KIT}_TEST_SRCS
  vtkDentalCaseStoreTest.cxx
  )

slicerMacroConfigureModuleCxxTestDriver(
  NAME ${KIT}
  SOURCES ${${KIT}_TEST_SRCS}
  TARGET_LIBRARIES ${KIT}
  WITH_VTK_DEBUG_LEAKS_CHECK
  WITH_VTK_ERROR_OUTPUT_CHECK
  )

simple_test(vtkDentalCaseStoreTest)