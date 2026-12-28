#include "vtkDentalCoordinateService.h"

#include <vtkIndent.h>
#include <vtkMatrix4x4.h>
#include <vtkObjectFactory.h>

#include <cmath>

vtkStandardNewMacro(vtkDentalCoordinateService);

vtkDentalCoordinateService::vtkDentalCoordinateService() = default;

void vtkDentalCoordinateService::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
}

namespace
{
bool AllFinite(const double* values, int count)
{
  for (int i = 0; i < count; ++i)
  {
    if (!std::isfinite(values[i]))
    {
      return false;
    }
  }
  return true;
}
}

bool vtkDentalCoordinateService::IsValidSpacing(const double spacing[3])
{
  if (spacing == nullptr)
  {
    return false;
  }
  return AllFinite(spacing, 3) && spacing[0] > 0.0 && spacing[1] > 0.0 && spacing[2] > 0.0;
}

void vtkDentalCoordinateService::LpsToRasDirectionCosines(const double lps[9], double ras[9])
{
  // RAS = diag(-1,-1,1) * LPS: flip first two rows.
  for (int col = 0; col < 3; ++col)
  {
    ras[col] = -lps[col];
    ras[3 + col] = -lps[3 + col];
    ras[6 + col] = lps[6 + col];
  }
}

bool vtkDentalCoordinateService::IsOrthonormal(const double directionCosines[9], double tolerance)
{
  if (directionCosines == nullptr || !AllFinite(directionCosines, 9))
  {
    return false;
  }
  // Check each row is unit length and rows are mutually orthogonal.
  for (int row = 0; row < 3; ++row)
  {
    const double* r = directionCosines + row * 3;
    double norm = std::sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    if (std::abs(norm - 1.0) > tolerance)
    {
      return false;
    }
    for (int other = row + 1; other < 3; ++other)
    {
      const double* o = directionCosines + other * 3;
      double dot = r[0] * o[0] + r[1] * o[1] + r[2] * o[2];
      if (std::abs(dot) > tolerance)
      {
        return false;
      }
    }
  }
  return true;
}

bool vtkDentalCoordinateService::AreConsistent(const double a[9], const double b[9], double tolerance)
{
  if (a == nullptr || b == nullptr)
  {
    return false;
  }
  for (int i = 0; i < 9; ++i)
  {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i]))
    {
      return false;
    }
    if (std::abs(a[i] - b[i]) > tolerance)
    {
      return false;
    }
  }
  return true;
}

bool vtkDentalCoordinateService::VoxelToPhysical(const double ijk[3], const double spacing[3],
  const double origin[3], const double directionCosines[9], int outputSpace, double output[3])
{
  if (ijk == nullptr || spacing == nullptr || origin == nullptr || directionCosines == nullptr || output == nullptr)
  {
    return false;
  }
  if (!AllFinite(ijk, 3) || !AllFinite(spacing, 3) || !AllFinite(origin, 3) || !AllFinite(directionCosines, 9))
  {
    return false;
  }
  // voxel -> LPS: p = origin + D * (spacing .* ijk)
  double scaled[3];
  double lps[3];
  for (int i = 0; i < 3; ++i)
  {
    scaled[i] = spacing[i] * ijk[i];
  }
  for (int row = 0; row < 3; ++row)
  {
    const double* d = directionCosines + row * 3;
    lps[row] = origin[row] + d[0] * scaled[0] + d[1] * scaled[1] + d[2] * scaled[2];
  }
  if (outputSpace == 0)
  {
    output[0] = lps[0];
    output[1] = lps[1];
    output[2] = lps[2];
  }
  else
  {
    // LPS -> RAS
    output[0] = -lps[0];
    output[1] = -lps[1];
    output[2] = lps[2];
  }
  return true;
}

bool vtkDentalCoordinateService::PhysicalToVoxel(const double xyz[3], const double spacing[3],
  const double origin[3], const double directionCosines[9], int outputSpace, int ijk[3])
{
  if (xyz == nullptr || spacing == nullptr || origin == nullptr || directionCosines == nullptr || ijk == nullptr)
  {
    return false;
  }
  if (!AllFinite(xyz, 3) || !AllFinite(spacing, 3) || !AllFinite(origin, 3) || !AllFinite(directionCosines, 9))
  {
    return false;
  }
  // world -> LPS
  double lps[3];
  if (outputSpace == 0)
  {
    lps[0] = xyz[0];
    lps[1] = xyz[1];
    lps[2] = xyz[2];
  }
  else
  {
    lps[0] = -xyz[0];
    lps[1] = -xyz[1];
    lps[2] = xyz[2];
  }
  // LPS -> voxel: v = D^T * ((p - origin) ./ spacing)
  double translated[3];
  double scaled[3];
  for (int i = 0; i < 3; ++i)
  {
    translated[i] = lps[i] - origin[i];
    scaled[i] = translated[i] / spacing[i];
  }
  double voxel[3];
  for (int col = 0; col < 3; ++col)
  {
    voxel[col] = directionCosines[col] * scaled[0]
      + directionCosines[3 + col] * scaled[1]
      + directionCosines[6 + col] * scaled[2];
  }
  ijk[0] = static_cast<int>(std::floor(voxel[0]));
  ijk[1] = static_cast<int>(std::floor(voxel[1]));
  ijk[2] = static_cast<int>(std::floor(voxel[2]));
  return true;
}

bool vtkDentalCoordinateService::VoxelToRasMatrix(const double spacing[3], const double origin[3],
  const double directionCosines[9], vtkMatrix4x4* matrix)
{
  if (spacing == nullptr || origin == nullptr || directionCosines == nullptr || matrix == nullptr)
  {
    return false;
  }
  if (!AllFinite(spacing, 3) || !AllFinite(origin, 3) || !AllFinite(directionCosines, 9))
  {
    return false;
  }
  double ras[9];
  this->LpsToRasDirectionCosines(directionCosines, ras);
  matrix->Identity();
  for (int row = 0; row < 3; ++row)
  {
    for (int col = 0; col < 3; ++col)
    {
      // matrix maps voxel axes to RAS: element = ras[col][row] (column = voxel axis)
      matrix->SetElement(row, col, ras[col * 3 + row] * spacing[col]);
    }
    matrix->SetElement(row, 3, -origin[row]);
  }
  return true;
}