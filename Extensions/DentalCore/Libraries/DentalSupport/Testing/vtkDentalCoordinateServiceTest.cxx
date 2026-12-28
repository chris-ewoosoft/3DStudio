#include "vtkDentalCoordinateService.h"

#include "vtkMatrix4x4.h"
#include "vtkNew.h"

#include <cstdlib>
#include <iostream>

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

// Identity orientation (axis-aligned volume): IJK->LPS uses spacing directly.
int vtkDentalCoordinateServiceTest(int, char*[])
{
  vtkNew<vtkDentalCoordinateService> service;

  double identity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  double spacing[3] = {0.4, 0.4, 0.3}; // anisotropic voxel (dental CBCT typical)
  double origin[3] = {-10.0, -20.0, -30.0};

  // VoxelToPhysical LPS.
  double ijk[3] = {5, 10, 20};
  double out[3];
  Check(service->VoxelToPhysical(ijk, spacing, origin, identity, 0, out), "VoxelToPhysical LPS ran");
  Check(std::abs(out[0] - (-8.0)) < 1e-9, "LPS X = origin + 5*0.4");
  Check(std::abs(out[1] - (-16.0)) < 1e-9, "LPS Y = origin + 10*0.4");
  Check(std::abs(out[2] - (-24.0)) < 1e-9, "LPS Z = origin + 20*0.3");

  // VoxelToPhysical RAS flips X and Y of LPS.
  Check(service->VoxelToPhysical(ijk, spacing, origin, identity, 1, out), "VoxelToPhysical RAS ran");
  Check(std::abs(out[0] - 8.0) < 1e-9, "RAS X = -LPS X");
  Check(std::abs(out[1] - 16.0) < 1e-9, "RAS Y = -LPS Y");
  Check(std::abs(out[2] - (-24.0)) < 1e-9, "RAS Z = LPS Z");

  // Round trip physical -> voxel.
  int back[3];
  Check(service->PhysicalToVoxel(out, spacing, origin, identity, 1, back), "PhysicalToVoxel RAS ran");
  Check(back[0] == 5 && back[1] == 10 && back[2] == 20, "round trip returns original voxel");

  // 90-degree rotation about Z: rows (0,1,0), (-1,0,0), (0,0,1).
  double rotated[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1};
  Check(service->IsOrthonormal(rotated), "rotated directions are orthonormal");
  Check(!service->IsOrthonormal(identity == nullptr ? rotated : identity), "identity is orthonormal (sanity)");
  double bad[9] = {1, 0, 0, 0, 2, 0, 0, 0, 1};
  Check(!service->IsOrthonormal(bad), "scaled direction rejected");

  // Consistency check between two slice orientations.
  Check(service->AreConsistent(identity, identity), "identical directions consistent");
  Check(!service->AreConsistent(identity, rotated), "identity vs rotated inconsistent");

  // LpsToRasDirectionCosines.
  double ras[9];
  service->LpsToRasDirectionCosines(identity, ras);
  Check(ras[0] == -1.0 && ras[4] == -1.0 && ras[8] == 1.0, "LPS->RAS flips first two rows");

  // VoxelToRasMatrix: translation column equals -origin (RAS).
  vtkNew<vtkMatrix4x4> matrix;
  Check(service->VoxelToRasMatrix(spacing, origin, identity, matrix), "VoxelToRasMatrix ran");
  Check(std::abs(matrix->GetElement(0, 3) - 10.0) < 1e-9, "matrix translation X = -origin X");
  Check(std::abs(matrix->GetElement(1, 3) - 20.0) < 1e-9, "matrix translation Y = -origin Y");
  Check(std::abs(matrix->GetElement(2, 3) - (-30.0)) < 1e-9, "matrix translation Z = origin Z");
  Check(std::abs(matrix->GetElement(0, 0) - 0.4) < 1e-9, "matrix scale I = spacing I");
  Check(std::abs(matrix->GetElement(2, 2) - 0.3) < 1e-9, "matrix scale K = spacing K");

  // Spacing validation.
  double goodSpacing[3] = {0.25, 0.25, 0.25};
  double zeroSpacing[3] = {0.0, 0.25, 0.25};
  Check(service->IsValidSpacing(goodSpacing), "positive spacing valid");
  Check(!service->IsValidSpacing(zeroSpacing), "zero spacing invalid");

  if (failures == 0)
  {
    std::cout << "All vtkDentalCoordinateServiceTest checks passed.\n";
    return EXIT_SUCCESS;
  }
  std::cerr << failures << " check(s) failed.\n";
  return EXIT_FAILURE;
}