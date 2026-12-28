# Unit tests for the DentalCPR library (T015).
set(KIT vtkDentalCPR)

set(${KIT}_TEST_SRCS
  vtkDentalArchSamplerTest.cxx
  )

slicerMacroConfigureModuleCxxTestDriver(
  NAME ${KIT}
  SOURCES ${${KIT}_TEST_SRCS}
  TARGET_LIBRARIES ${KIT}
  WITH_VTK_DEBUG_LEAKS_CHECK
  WITH_VTK_ERROR_OUTPUT_CHECK
  )

simple_test(vtkDentalArchSamplerTest)