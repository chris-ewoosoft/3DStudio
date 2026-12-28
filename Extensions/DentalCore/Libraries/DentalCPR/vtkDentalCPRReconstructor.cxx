#include "vtkDentalCPRReconstructor.h"
#include "vtkDentalArchSampler.h"

#include <vtkImageData.h>
#include <vtkMatrix4x4.h>
#include <vtkPointData.h>
#include <vtkMath.h>

#include <cmath>
#include <limits>
#include <vector>

vtkStandardNewMacro(vtkDentalCPRReconstructor);

namespace
{
const double DegenerateTolerance = 1e-6;
}

vtkDentalCPRReconstructor::vtkDentalCPRReconstructor()
{
  this->InputVolume = nullptr;
  this->ArchSampler = nullptr;
  this->SampleStepMm = 1.0;
  this->SlabThicknessMm = 20.0;
  this->OutputHeight = 256;
  this->OutputSpacingMm[0] = 1.0;
  this->OutputSpacingMm[1] = 1.0;
  this->ProjectionMode = vtkDentalCPRReconstructor::PROJECTION_MAX;
}

vtkDentalCPRReconstructor::~vtkDentalCPRReconstructor() = default;

void vtkDentalCPRReconstructor::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "InputVolume: " << (this->InputVolume ? "set" : "null") << "\n";
  os << indent << "ArchSampler: " << (this->ArchSampler ? "set" : "null") << "\n";
  os << indent << "SampleStepMm: " << this->SampleStepMm << "\n";
  os << indent << "SlabThicknessMm: " << this->SlabThicknessMm << "\n";
  os << indent << "OutputHeight: " << this->OutputHeight << "\n";
  os << indent << "ProjectionMode: " << this->ProjectionMode << "\n";
  if (!this->LastErrorMessage.empty())
  {
    os << indent << "LastError: " << this->LastErrorMessage << "\n";
  }
}

bool vtkDentalCPRReconstructor::Reconstruct(vtkImageData* output)
{
  this->LastErrorMessage.clear();
  if (output == nullptr)
  {
    this->LastErrorMessage = "Output image is null.";
    return false;
  }
  if (this->InputVolume == nullptr)
  {
    this->LastErrorMessage = "No input volume set.";
    return false;
  }
  if (this->ArchSampler == nullptr)
  {
    this->LastErrorMessage = "No arch sampler set.";
    return false;
  }
  if (this->SampleStepMm <= 0.0 || this->SlabThicknessMm <= 0.0 || this->OutputHeight <= 0)
  {
    this->LastErrorMessage = "Invalid step, thickness or output height.";
    return false;
  }

  // Sample the arch.
  std::vector<double> positions, tangents, normals, binormals;
  const int sampleCount = this->ArchSampler->SampleArch(
    this->SampleStepMm, this->SlabThicknessMm, positions, tangents, normals, binormals);
  if (sampleCount <= 0)
  {
    this->LastErrorMessage = "Arch sampling failed: " + this->ArchSampler->GetLastErrorMessage();
    return false;
  }

  const int width = sampleCount;
  const int height = this->OutputHeight;
  output->SetDimensions(width, height, 1);
  output->SetSpacing(this->OutputSpacingMm[0], this->OutputSpacingMm[1], 1.0);
  output->SetOrigin(0.0, 0.0, 0.0);
  output->SetNumberOfScalarComponents(1);
  output->SetScalarTypeToDouble();
  output->AllocateScalars();

  // Volume geometry.
  vtkImageData* vol = this->InputVolume;
  int dims[3];
  vol->GetDimensions(dims);
  double spacing[3];
  vol->GetSpacing(spacing);
  double origin[3];
  vol->GetOrigin(origin);
  vtkMatrix4x4* ijkToRas = vtkMatrix4x4::New();
  vol->GetIJKToRASDirectionMatrix(ijkToRas);
  // Inverse maps physical point -> IJK.
  vtkMatrix4x4* rasToIjk = vtkMatrix4x4::New();
  rasToIjk->DeepCopy(ijkToRas);
  rasToIjk->Invert();
  ijkToRas->Delete();

  // Column buffer reused across columns.
  std::vector<double> column(static_cast<size_t>(height));

  for (int k = 0; k < width; ++k)
  {
    const double* pos = &positions[static_cast<size_t>(k) * 3];
    const double* nrm = &normals[static_cast<size_t>(k) * 3];
    const double* bin = &binormals[static_cast<size_t>(k) * 3];
    if (!this->ReconstructColumn(vol, pos, nrm, bin, this->SlabThicknessMm,
        height, this->OutputSpacingMm, this->ProjectionMode, column.data()))
    {
      rasToIjk->Delete();
      return false;
    }
    for (int j = 0; j < height; ++j)
    {
      double* px = static_cast<double*>(output->GetScalarPointer(k, j, 0));
      px[0] = column[static_cast<size_t>(j)];
    }
  }
  rasToIjk->Delete();
  return true;
}

bool vtkDentalCPRReconstructor::ReconstructColumn(vtkImageData* volume,
  const double position[3], const double normal[3], const double binormal[3],
  double thicknessMm, int height, double spacing[2],
  int mode, double* column)
{
  int dims[3];
  volume->GetDimensions(dims);
  double vs[3];
  volume->GetSpacing(vs);
  vtkMatrix4x4* rasToIjk = vtkMatrix4x4::New();
  vtkMatrix4x4* ijkToRas = vtkMatrix4x4::New();
  volume->GetIJKToRASDirectionMatrix(ijkToRas);
  rasToIjk->DeepCopy(ijkToRas);
  rasToIjk->Invert();
  ijkToRas->Delete();

  // Walk the slab along the binormal (through-thickness axis) and, within
  // each slab point, walk the output height along the normal direction.
  // We resample on a regular grid in physical space, projecting into volume
  // IJK coordinates with nearest-neighbor lookup.
  const double halfThickness = thicknessMm * 0.5;
  const double topOffset = (height - 1) * 0.5 * spacing[1];

  for (int j = 0; j < height; ++j)
  {
    const double hOffset = (static_cast<double>(j) - (height - 1) * 0.5) * spacing[1];

    // Accumulate over the slab: for simplicity and speed, project the slab
    // as a single line along the binormal at the arch position, stepping by
    // the volume's smallest spacing, then apply the chosen projection.
    double acc = 0.0;
    int samples = 0;
    double extreme = (mode == vtkDentalCPRReconstructor::PROJECTION_MIN)
      ? std::numeric_limits<double>::max()
      : std::numeric_limits<double>::lowest();

    const double step = std::min(std::min(vs[0], vs[1]), vs[2]);
    const int slabSteps = std::max(1, static_cast<int>(thicknessMm / step));
    for (int s = 0; s <= slabSteps; ++s)
    {
      const double frac = (slabSteps == 0) ? 0.0
        : (static_cast<double>(s) / slabSteps) - 0.5;
      const double along = frac * thicknessMm;
      const double px = position[0] + normal[0] * hOffset + binormal[0] * along;
      const double py = position[1] + normal[1] * hOffset + binormal[1] * along;
      const double pz = position[2] + normal[2] * hOffset + binormal[2] * along;

      double ijk[4] = { 0.0, 0.0, 0.0, 1.0 };
      rasToIjk->MultiplyPoint(px, py, pz, ijk);
      const int ii = static_cast<int>(std::floor(ijk[0]));
      const int jj = static_cast<int>(std::floor(ijk[1]));
      const int kk = static_cast<int>(std::floor(ijk[2]));
      if (ii < 0 || ii >= dims[0] || jj < 0 || jj >= dims[1] || kk < 0 || kk >= dims[2])
      {
        continue; // outside volume: skip (treated as background)
      }
      const double* sca = static_cast<const double*>(
        volume->GetScalarPointer(ii, jj, kk));
      const double v = sca ? sca[0] : 0.0;
      acc += v;
      ++samples;
      if (mode == vtkDentalCPRReconstructor::PROJECTION_MAX)
      {
        if (v > extreme) { extreme = v; }
      }
      else if (mode == vtkDentalCPRReconstructor::PROJECTION_MIN)
      {
        if (v < extreme) { extreme = v; }
      }
    }
    (void)topOffset;

    if (samples == 0)
    {
      column[j] = 0.0;
    }
    else if (mode == vtkDentalCPRReconstructor::PROJECTION_MEAN)
    {
      column[j] = acc / samples;
    }
    else
    {
      column[j] = extreme;
    }
  }
  rasToIjk->Delete();
  return true;
}