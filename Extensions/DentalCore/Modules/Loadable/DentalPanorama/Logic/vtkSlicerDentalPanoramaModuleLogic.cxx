#include "vtkSlicerDentalPanoramaModuleLogic.h"
#include "vtkDentalArchSampler.h"

#include <vtkMath.h>
#include <vtkObjectFactory.h>

vtkStandardNewMacro(vtkSlicerDentalPanoramaModuleLogic);

vtkSlicerDentalPanoramaModuleLogic::vtkSlicerDentalPanoramaModuleLogic()
{
  this->ArchSampler = nullptr;
  this->ArchIndex = 0;
}

vtkSlicerDentalPanoramaModuleLogic::~vtkSlicerDentalPanoramaModuleLogic() = default;

void vtkSlicerDentalPanoramaModuleLogic::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "ArchSampler: " << (this->ArchSampler ? "set" : "null") << "\n";
  os << indent << "ArchIndex: " << this->ArchIndex << "\n";
  if (!this->LastErrorMessage.empty())
  {
    os << indent << "LastError: " << this->LastErrorMessage << "\n";
  }
}

bool vtkSlicerDentalPanoramaModuleLogic::GetArchPosition(double position[3])
{
  this->LastErrorMessage.clear();
  if (!this->ArchSampler)
  {
    this->LastErrorMessage = "No arch sampler set.";
    return false;
  }
  std::vector<double> pos, tan, nrm, bin;
  const int count = this->ArchSampler->SampleArch(1.0, 0.0, pos, tan, nrm, bin);
  if (count <= 0)
  {
    this->LastErrorMessage = "Arch sampling failed: " + this->ArchSampler->GetLastErrorMessage();
    return false;
  }
  int idx = this->ArchIndex;
  if (idx < 0) { idx = 0; }
  if (idx >= count) { idx = count - 1; }
  position[0] = pos[static_cast<size_t>(idx) * 3];
  position[1] = pos[static_cast<size_t>(idx) * 3 + 1];
  position[2] = pos[static_cast<size_t>(idx) * 3 + 2];
  return true;
}

bool vtkSlicerDentalPanoramaModuleLogic::GetArchFrame(double tangent[3], double normal[3], double binormal[3])
{
  this->LastErrorMessage.clear();
  if (!this->ArchSampler)
  {
    this->LastErrorMessage = "No arch sampler set.";
    return false;
  }
  std::vector<double> pos, tan, nrm, bin;
  const int count = this->ArchSampler->SampleArch(1.0, 0.0, pos, tan, nrm, bin);
  if (count <= 0)
  {
    this->LastErrorMessage = "Arch sampling failed: " + this->ArchSampler->GetLastErrorMessage();
    return false;
  }
  int idx = this->ArchIndex;
  if (idx < 0) { idx = 0; }
  if (idx >= count) { idx = count - 1; }
  tangent[0] = tan[static_cast<size_t>(idx) * 3];
  tangent[1] = tan[static_cast<size_t>(idx) * 3 + 1];
  tangent[2] = tan[static_cast<size_t>(idx) * 3 + 2];
  normal[0] = nrm[static_cast<size_t>(idx) * 3];
  normal[1] = nrm[static_cast<size_t>(idx) * 3 + 1];
  normal[2] = nrm[static_cast<size_t>(idx) * 3 + 2];
  binormal[0] = bin[static_cast<size_t>(idx) * 3];
  binormal[1] = bin[static_cast<size_t>(idx) * 3 + 1];
  binormal[2] = bin[static_cast<size_t>(idx) * 3 + 2];
  return true;
}

bool vtkSlicerDentalPanoramaModuleLogic::PixelToRay(int column, int row, double rowSpacingMm,
  double origin[3], double direction[3], bool& rayIsComplete)
{
  this->LastErrorMessage.clear();
  rayIsComplete = false;

  double pos[3], tan[3], nrm[3], bin[3];
  // column drives the arch index; row offsets along the normal (slab axis).
  const int savedIndex = this->ArchIndex;
  this->ArchIndex = column;
  const bool okPos = this->GetArchPosition(pos);
  const bool okFrame = this->GetArchFrame(tan, nrm, bin);
  this->ArchIndex = savedIndex;
  if (!okPos || !okFrame)
  {
    return false;
  }

  origin[0] = pos[0] + nrm[0] * row * rowSpacingMm;
  origin[1] = pos[1] + nrm[1] * row * rowSpacingMm;
  origin[2] = pos[2] + nrm[2] * row * rowSpacingMm;
  direction[0] = bin[0];
  direction[1] = bin[1];
  direction[2] = bin[2];

  // The ray is only "complete" once a depth selection exists; callers that
  // need a unique 3D point must set a depth first (T017 constraint).
  return true;
}