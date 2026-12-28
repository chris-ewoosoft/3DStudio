// Unit tests for vtkDentalScanRegistration (T029).
#include "vtkDentalScanRegistration.h"

#include "vtkNew.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
int failures = 0;

void Check(bool condition, const char* what)
{
  if (!condition)
  {
    std::cerr << "FAIL: " << what << "\n";
    ++failures;
  }
}
}

// A pure translation of 10 mm along X is recovered by landmark alignment.
int vtkDentalScanRegistrationTest(int, char*[])
{
  vtkNew<vtkDentalScanRegistration> reg;

  // Fixed points form an L-shaped marker set.
  const std::vector<double> fixed = {
     0.0,   0.0, 0.0,
    30.0,  0.0, 0.0,
    30.0, 30.0, 0.0 };

  // Moving points: the same set translated by (+10, -5, +2) mm.
  const double offset[3] = { 10.0, -5.0, 2.0 };
  std::vector<double> moving(fixed.size());
  for (size_t i = 0; i < fixed.size(); i += 3)
  {
    moving[i] = fixed[i] + offset[0];
    moving[i + 1] = fixed[i + 1] + offset[1];
    moving[i + 2] = fixed[i + 2] + offset[2];
  }

  // Landmark pairs (moving, fixed).
  const double lm0[3] = { 10.0, -5.0, 2.0 }, lf0[3] = { 0.0, 0.0, 0.0 };
  const double lm1[3] = { 40.0, -5.0, 2.0 }, lf1[3] = { 30.0, 0.0, 0.0 };
  const double lm2[3] = { 40.0, 25.0, 2.0 }, lf2[3] = { 30.0, 30.0, 0.0 };
  reg->AddLandmarkPair(lm0, lf0);
  reg->AddLandmarkPair(lm1, lf1);
  reg->AddLandmarkPair(lm2, lf2);

  // Independent fiducials NOT used in fitting.
  const double im[3] = { 15.0, 12.0, 2.0 }, ifx[3] = { 5.0, 17.0, 0.0 };
  reg->AddIndependentFiducial(im, ifx);

  reg->SetMovingPoints(moving);
  reg->SetFixedPoints(fixed);

  double transform[16] = {
    1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0, 1, 0,
    0, 0, 0, 1 };
  Check(reg->Register(transform), "Register should succeed for pure translation");
  Check(reg->GetLastErrorMessage().empty(), "no error message on success");

  // The translation component must recover the offset.
  Check(std::fabs(transform[12] - offset[0]) < 1e-6, "translation X recovered");
  Check(std::fabs(transform[13] - offset[1]) < 1e-6, "translation Y recovered");
  Check(std::fabs(transform[14] - offset[2]) < 1e-6, "translation Z recovered");

  // Independent error must be near zero (fiducial is consistent with the fit).
  Check(reg->GetIndependentErrorMM() >= 0.0 && reg->GetIndependentErrorMM() < 0.5,
        "independent fiducial error small");

  // Original transform preserved for undo.
  Check(std::fabs(reg->GetOriginalTransform()[12] - 0.0) < 1e-9, "original transform preserved");

  // Failure path: too few landmarks.
  vtkNew<vtkDentalScanRegistration> reg2;
  reg2->SetMovingPoints(moving);
  reg2->SetFixedPoints(fixed);
  const double lmOnly[3] = { 10.0, -5.0, 2.0 }, lfOnly[3] = { 0.0, 0.0, 0.0 };
  reg2->AddLandmarkPair(lmOnly, lfOnly);
  double t2[16] = {
    1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0, 1, 0,
    0, 0, 0, 1 };
  Check(!reg2->Register(t2), "Register fails with too few landmarks");
  Check(!reg2->GetLastErrorMessage().empty(), "failure carries a message");

  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}