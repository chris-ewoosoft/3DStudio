#include "vtkSlicerDentalImplantModuleLogic.h"

#include <vtkMath.h>
#include <vtkObjectFactory.h>

#include <cmath>
#include <sstream>

vtkStandardNewMacro(vtkSlicerDentalImplantModuleLogic);

vtkSlicerDentalImplantModuleLogic::vtkSlicerDentalImplantModuleLogic() = default;

vtkSlicerDentalImplantModuleLogic::~vtkSlicerDentalImplantModuleLogic() = default;

void vtkSlicerDentalImplantModuleLogic::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  if (!this->LastErrorMessage.empty())
  {
    os << indent << "LastError: " << this->LastErrorMessage << "\n";
  }
}

bool vtkSlicerDentalImplantModuleLogic::ValidateEntry(const ImplantEntry& entry) const
{
  this->LastErrorMessage.clear();
  if (entry.Code.empty())
  {
    this->LastErrorMessage = "Implant code is empty.";
    return false;
  }
  if (!std::isfinite(entry.DiameterMM) || entry.DiameterMM <= 0.0)
  {
    this->LastErrorMessage = "Implant " + entry.Code + ": diameter must be positive.";
    return false;
  }
  if (!std::isfinite(entry.LengthMM) || entry.LengthMM <= 0.0)
  {
    this->LastErrorMessage = "Implant " + entry.Code + ": length must be positive.";
    return false;
  }
  const double ax = entry.AxisX, ay = entry.AxisY, az = entry.AxisZ;
  if (!std::isfinite(ax) || !std::isfinite(ay) || !std::isfinite(az))
  {
    this->LastErrorMessage = "Implant " + entry.Code + ": axis has non-finite values.";
    return false;
  }
  const double len = std::sqrt(ax * ax + ay * ay + az * az);
  if (std::fabs(len - 1.0) > 1e-3)
  {
    this->LastErrorMessage = "Implant " + entry.Code + ": axis is not a unit vector.";
    return false;
  }
  if (entry.Units != "mm")
  {
    this->LastErrorMessage = "Implant " + entry.Code + ": units must be mm.";
    return false;
  }
  if (entry.MeshVersion < 0)
  {
    this->LastErrorMessage = "Implant " + entry.Code + ": mesh version is negative.";
    return false;
  }
  return true;
}

bool vtkSlicerDentalImplantModuleLogic::ValidateCatalog(const std::vector<ImplantEntry>& catalog) const
{
  for (const auto& e : catalog)
  {
    if (!this->ValidateEntry(e))
    {
      return false;
    }
  }
  return true;
}

void vtkSlicerDentalImplantModuleLogic::BuildPlacementTransform(const double positionRAS[3], double rotationZDeg, double matrix[16])
{
  // Column-major 4x4 identity first.
  for (int i = 0; i < 16; ++i) { matrix[i] = 0.0; }
  matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0;

  const double rad = rotationZDeg * vtkMath::Pi() / 180.0;
  const double c = std::cos(rad);
  const double s = std::sin(rad);

  // Rotation about Z (implant local +Z stays +Z).
  matrix[0] = c; matrix[1] = s;
  matrix[4] = -s; matrix[5] = c;

  // Translation.
  matrix[12] = positionRAS[0];
  matrix[13] = positionRAS[1];
  matrix[14] = positionRAS[2];
}

void vtkSlicerDentalImplantModuleLogic::WorldToImplantLocal(const double worldRAS[3], const double placement[16], double local[3])
{
  // Invert the rigid transform: local = R^T * (world - t).
  const double tx = placement[12], ty = placement[13], tz = placement[14];
  const double dx = worldRAS[0] - tx;
  const double dy = worldRAS[1] - ty;
  const double dz = worldRAS[2] - tz;
  // R columns: (m0, m1, 0), (-m4... ) from BuildPlacementTransform layout.
  const double r00 = placement[0], r01 = placement[4];
  const double r10 = placement[1], r11 = placement[5];
  local[0] = r00 * dx + r10 * dy;
  local[1] = r01 * dx + r11 * dy;
  local[2] = dz;
}