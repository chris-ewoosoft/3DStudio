#include "vtkSlicerDentalViewerModuleLogic.h"

#include <vtkCommand.h>
#include <vtkIndent.h>
#include <vtkObjectFactory.h>

#include <cmath>

vtkStandardNewMacro(vtkSlicerDentalViewerModuleLogic);

vtkSlicerDentalViewerModuleLogic::vtkSlicerDentalViewerModuleLogic() = default;

void vtkSlicerDentalViewerModuleLogic::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "CrosshairPosition: " << this->CrosshairPosition[0] << ", "
     << this->CrosshairPosition[1] << ", " << this->CrosshairPosition[2] << "\n";
  os << indent << "SliceOffsets: " << this->SliceOffsets[0] << ", "
     << this->SliceOffsets[1] << ", " << this->SliceOffsets[2] << "\n";
  os << indent << "Window/Level: " << this->Window << "/" << this->Level << "\n";
  os << indent << "SlabEnabled: " << (this->SlabEnabled ? "true" : "false") << "\n";
  os << indent << "ZoomFactor: " << this->ZoomFactor << "\n";
}

bool vtkSlicerDentalViewerModuleLogic::SetCrosshairPosition(double x, double y, double z)
{
  if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
  {
    return false;
  }
  this->CrosshairPosition[0] = x;
  this->CrosshairPosition[1] = y;
  this->CrosshairPosition[2] = z;
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return true;
}

void vtkSlicerDentalViewerModuleLogic::GetCrosshairPosition(double position[3])
{
  if (position == nullptr)
  {
    return;
  }
  position[0] = this->CrosshairPosition[0];
  position[1] = this->CrosshairPosition[1];
  position[2] = this->CrosshairPosition[2];
}

bool vtkSlicerDentalViewerModuleLogic::SetSliceOffset(SliceAxis axis, int offset)
{
  if (axis < Axial || axis > Sagittal)
  {
    return false;
  }
  if (offset < 0)
  {
    return false;
  }
  this->SliceOffsets[axis] = offset;
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return true;
}

int vtkSlicerDentalViewerModuleLogic::GetSliceOffset(SliceAxis axis)
{
  if (axis < Axial || axis > Sagittal)
  {
    return -1;
  }
  return this->SliceOffsets[axis];
}

bool vtkSlicerDentalViewerModuleLogic::SetWindowLevel(double window, double level)
{
  if (window <= 0.0 || !std::isfinite(window) || !std::isfinite(level))
  {
    return false;
  }
  this->Window = window;
  this->Level = level;
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return true;
}

void vtkSlicerDentalViewerModuleLogic::GetWindowLevel(double& window, double& level)
{
  window = this->Window;
  level = this->Level;
}

bool vtkSlicerDentalViewerModuleLogic::SetSlab(bool enabled, const double normal[3], const double center[3])
{
  if (normal == nullptr || center == nullptr)
  {
    return false;
  }
  for (int i = 0; i < 3; ++i)
  {
    if (!std::isfinite(normal[i]) || !std::isfinite(center[i]))
    {
      return false;
    }
  }
  double norm = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
  if (norm <= 0.0)
  {
    return false;
  }
  this->SlabEnabled = enabled;
  for (int i = 0; i < 3; ++i)
  {
    this->SlabNormal[i] = normal[i] / norm;
    this->SlabCenter[i] = center[i];
  }
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return true;
}

bool vtkSlicerDentalViewerModuleLogic::GetSlabState(bool& enabled, double normal[3], double center[3])
{
  enabled = this->SlabEnabled;
  if (normal != nullptr)
  {
    normal[0] = this->SlabNormal[0];
    normal[1] = this->SlabNormal[1];
    normal[2] = this->SlabNormal[2];
  }
  if (center != nullptr)
  {
    center[0] = this->SlabCenter[0];
    center[1] = this->SlabCenter[1];
    center[2] = this->SlabCenter[2];
  }
  return true;
}

bool vtkSlicerDentalViewerModuleLogic::SetZoom(double factor)
{
  if (factor <= 0.0 || !std::isfinite(factor))
  {
    return false;
  }
  this->ZoomFactor = factor;
  this->InvokeEvent(vtkCommand::ModifiedEvent);
  return true;
}

bool vtkSlicerDentalViewerModuleLogic::IsOffsetInRange(SliceAxis axis, int offset, int extent) const
{
  if (axis < Axial || axis > Sagittal || extent <= 0)
  {
    return false;
  }
  return offset >= 0 && offset < extent;
}