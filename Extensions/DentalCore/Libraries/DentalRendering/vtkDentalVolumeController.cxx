#include "vtkDentalVolumeController.h"

#include <vtkCommand.h>
#include <vtkIndent.h>
#include <vtkObjectFactory.h>

#include <algorithm>
#include <cmath>

vtkStandardNewMacro(vtkDentalVolumeController);

vtkDentalVolumeController::vtkDentalVolumeController()
  : PresetName("Bone")
  , RoiSet(false)
  , RoiBounds{0.0, 0.0, 0.0, 0.0, 0.0, 0.0}
  , Mode(Interactive)
{
}

void vtkDentalVolumeController::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "PresetName: " << this->PresetName << "\n";
  os << indent << "RoiSet: " << (this->RoiSet ? "true" : "false") << "\n";
  os << indent << "ClippingPlanes: " << this->ClippingPlanes.size() << "\n";
  os << indent << "QualityMode: " << (this->Mode == Interactive ? "Interactive" : "Static") << "\n";
}

bool vtkDentalVolumeController::ApplyPreset(const std::string& presetName)
{
  if (presetName != "Bone" && presetName != "Tooth" && presetName != "Custom")
  {
    return false;
  }
  this->PresetName = presetName;
  // Bone: W=1500/L=300 (cortical bone emphasis). Tooth: W=2500/L=600
  // (enamel/dentin separation). Transfer function points are wired to
  // vtkMRMLVolumeProperty at integration time.
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return true;
}

std::string vtkDentalVolumeController::GetPresetName() const
{
  return this->PresetName;
}

bool vtkDentalVolumeController::SetRoiBounds(const double bounds[6])
{
  if (bounds == nullptr)
  {
    return false;
  }
  for (int i = 0; i < 6; ++i)
  {
    if (!std::isfinite(bounds[i]))
    {
      return false;
    }
  }
  if (bounds[1] <= bounds[0] || bounds[3] <= bounds[2] || bounds[5] <= bounds[4])
  {
    return false;
  }
  for (int i = 0; i < 6; ++i)
  {
    this->RoiBounds[i] = bounds[i];
  }
  this->RoiSet = true;
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return true;
}

bool vtkDentalVolumeController::GetRoiBounds(double bounds[6]) const
{
  if (!this->RoiSet || bounds == nullptr)
  {
    return false;
  }
  for (int i = 0; i < 6; ++i)
  {
    bounds[i] = this->RoiBounds[i];
  }
  return true;
}

void vtkDentalVolumeController::ClearRoi()
{
  this->RoiSet = false;
  this->InvokeEvent(vtkCommand::ModifiedEvent);
}

int vtkDentalVolumeController::AddClippingPlane(const double origin[3], const double normal[3])
{
  if (origin == nullptr || normal == nullptr)
  {
    return -1;
  }
  for (int i = 0; i < 3; ++i)
  {
    if (!std::isfinite(origin[i]) || !std::isfinite(normal[i]))
    {
      return -1;
    }
  }
  double norm = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
  if (norm <= 0.0)
  {
    return -1;
  }
  std::array<double, 6> plane;
  for (int i = 0; i < 3; ++i)
  {
    plane[i] = origin[i];
    plane[3 + i] = normal[i] / norm;
  }
  this->ClippingPlanes.push_back(plane);
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return static_cast<int>(this->ClippingPlanes.size() - 1);
}

void vtkDentalVolumeController::ClearClippingPlanes()
{
  this->ClippingPlanes.clear();
  this->InvokeEvent(vtkCommand::ModifiedEvent);
}

int vtkDentalVolumeController::GetClippingPlaneCount() const
{
  return static_cast<int>(this->ClippingPlanes.size());
}

void vtkDentalVolumeController::SetQualityMode(QualityMode mode)
{
  this->Mode = mode;
  this->InvokeEvent(vtkCommand::ModifiedEvent);
}

vtkDentalVolumeController::QualityMode vtkDentalVolumeController::GetQualityMode() const
{
  return this->Mode;
}

double vtkDentalVolumeController::EstimateVolumeVramMib(int dimensions[3], double bytesPerVoxel) const
{
  if (dimensions == nullptr || bytesPerVoxel <= 0.0)
  {
    return 0.0;
  }
  double voxels = 1.0;
  for (int i = 0; i < 3; ++i)
  {
    voxels *= std::max(dimensions[i], 0);
  }
  return voxels * bytesPerVoxel / (1024.0 * 1024.0);
}

bool vtkDentalVolumeController::FitsInVramBudget(int dimensions[3], double bytesPerVoxel, double budgetMib) const
{
  if (budgetMib <= 0.0)
  {
    return false;
  }
  // The rendered volume plus mip-map/pyramid overhead (~33%).
  return this->EstimateVolumeVramMib(dimensions, bytesPerVoxel) * 1.33 <= budgetMib;
}