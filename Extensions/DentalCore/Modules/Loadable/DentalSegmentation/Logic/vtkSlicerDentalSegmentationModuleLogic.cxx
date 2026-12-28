#include "vtkSlicerDentalSegmentationModuleLogic.h"

#include "vtkDentalAtomicFileWriter.h"

#include <vtkMath.h>
#include <vtkNew.h>
#include <vtkImageData.h>
#include <vtkMarchingCubes.h>
#include <vtkPolyData.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <vector>

vtkStandardNewMacro(vtkSlicerDentalSegmentationModuleLogic);

//----------------------------------------------------------------------------
vtkSlicerDentalSegmentationModuleLogic::vtkSlicerDentalSegmentationModuleLogic() = default;

//----------------------------------------------------------------------------
vtkSlicerDentalSegmentationModuleLogic::~vtkSlicerDentalSegmentationModuleLogic() = default;

//----------------------------------------------------------------------------
void vtkSlicerDentalSegmentationModuleLogic::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalSegmentationModuleLogic::ThresholdSegment(
  const std::vector<double>& volume, const int dims[3],
  double lower, double upper, std::vector<unsigned char>& labelMap)
{
  if (dims == nullptr || dims[0] <= 0 || dims[1] <= 0 || dims[2] <= 0)
  {
    this->LastErrorMessage = "Invalid volume dimensions.";
    return false;
  }
  if (lower > upper)
  {
    std::swap(lower, upper);
  }
  const size_t expected = static_cast<size_t>(dims[0]) * dims[1] * dims[2];
  if (volume.size() != expected)
  {
    this->LastErrorMessage = "Volume size does not match dimensions.";
    return false;
  }
  labelMap.assign(expected, 0);
  for (size_t i = 0; i < expected; ++i)
  {
    labelMap[i] = (volume[i] >= lower && volume[i] <= upper) ? 1 : 0;
  }
  return true;
}

//----------------------------------------------------------------------------
void vtkSlicerDentalSegmentationModuleLogic::EditRegionSphere(
  std::vector<unsigned char>& labelMap, const int dims[3],
  const int centerIJK[3], int radiusVoxels, unsigned char label, bool erase)
{
  if (labelMap.empty() || dims == nullptr || centerIJK == nullptr || radiusVoxels <= 0)
  {
    return;
  }
  const double r2 = static_cast<double>(radiusVoxels) * radiusVoxels;
  for (int k = std::max(0, centerIJK[2] - radiusVoxels); k < std::min(dims[2], centerIJK[2] + radiusVoxels + 1); ++k)
  {
    for (int j = std::max(0, centerIJK[1] - radiusVoxels); j < std::min(dims[1], centerIJK[1] + radiusVoxels + 1); ++j)
    {
      for (int i = std::max(0, centerIJK[0] - radiusVoxels); i < std::min(dims[0], centerIJK[0] + radiusVoxels + 1); ++i)
      {
        const double dx = i - centerIJK[0];
        const double dy = j - centerIJK[1];
        const double dz = k - centerIJK[2];
        if (dx * dx + dy * dy + dz * dz > r2)
        {
          continue;
        }
        const size_t idx = static_cast<size_t>(k) * dims[0] * dims[1] +
                           static_cast<size_t>(j) * dims[0] + i;
        if (idx < labelMap.size())
        {
          labelMap[idx] = erase ? 0 : label;
        }
      }
    }
  }
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalSegmentationModuleLogic::ExtractSurface(
  const std::vector<unsigned char>& labelMap, const int dims[3],
  const double spacing[3], const double originRAS[3],
  unsigned char label,
  std::vector<double>& pointsWorld, std::vector<int>& triangles)
{
  pointsWorld.clear();
  triangles.clear();
  if (labelMap.empty() || dims == nullptr || spacing == nullptr || originRAS == nullptr)
  {
    this->LastErrorMessage = "Invalid inputs for surface extraction.";
    return false;
  }
  const size_t expected = static_cast<size_t>(dims[0]) * dims[1] * dims[2];
  if (labelMap.size() != expected)
  {
    this->LastErrorMessage = "Label map size does not match dimensions.";
    return false;
  }

  // Convert the label map to a vtkImageData for marching cubes.
  vtkNew<vtkImageData> image;
  image->SetDimensions(dims[0], dims[1], dims[2], 1, 0);
  image->SetSpacing(spacing[0], spacing[1], spacing[2]);
  image->SetOrigin(originRAS[0], originRAS[1], originRAS[2]);
  image->AllocateScalars(VTK_UNSIGNED_CHAR, 1);
  unsigned char* scalars = static_cast<unsigned char*>(image->GetScalarPointer());
  // VTK image data is z-slice major with x fastest -- matches our layout.
  std::memcpy(scalars, labelMap.data(), expected);

  vtkNew<vtkMarchingCubes> mc;
  mc->SetInputConnection(image->GetProducerPort());
  mc->SetValue(0, static_cast<double>(label));
  mc->Update();

  vtkPolyData* poly = mc->GetOutput();
  if (!poly || poly->GetNumberOfPoints() == 0)
  {
    this->LastErrorMessage = "No surface extracted for the requested label.";
    return false;
  }

  double p[3];
  for (vtkIdType i = 0; i < poly->GetNumberOfPoints(); ++i)
  {
    poly->GetPoint(i, p);
    pointsWorld.push_back(p[0]);
    pointsWorld.push_back(p[1]);
    pointsWorld.push_back(p[2]);
  }
  vtkIdType npts = 0;
  const vtkIdType* pts = nullptr;
  for (vtkIdType cell = 0; cell < poly->GetNumberOfCells(); ++cell)
  {
    poly->GetCellPoints(cell, npts, pts);
    for (vtkIdType k = 0; k < npts; ++k)
    {
      triangles.push_back(static_cast<int>(pts[k]));
    }
  }
  return true;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalSegmentationModuleLogic::SaveMask(
  const std::vector<unsigned char>& labelMap, const int dims[3],
  const double spacing[3], const double originRAS[3],
  const double ijkToRAS[16], const std::string& path) const
{
  if (labelMap.empty() || dims == nullptr || spacing == nullptr ||
      originRAS == nullptr || ijkToRAS == nullptr)
  {
    this->LastErrorMessage = "Invalid inputs for mask save.";
    return false;
  }
  // Header: magic, version, dims, spacing, origin, ijkToRAS, then voxels.
  // Build the complete byte buffer in memory, then write it atomically.
  const char magic[8] = { 'T', 'S', 'D', 'M', 'A', 'S', 'K', '1' };
  std::vector<char> bytes;
  bytes.reserve(8 + sizeof(int) * 3 + sizeof(double) * (3 + 3 + 16) + labelMap.size());
  bytes.insert(bytes.end(), magic, magic + 8);
  const char* dimsBytes = reinterpret_cast<const char*>(dims);
  bytes.insert(bytes.end(), dimsBytes, dimsBytes + sizeof(int) * 3);
  const char* spacingBytes = reinterpret_cast<const char*>(spacing);
  bytes.insert(bytes.end(), spacingBytes, spacingBytes + sizeof(double) * 3);
  const char* originBytes = reinterpret_cast<const char*>(originRAS);
  bytes.insert(bytes.end(), originBytes, originBytes + sizeof(double) * 3);
  const char* transformBytes = reinterpret_cast<const char*>(ijkToRAS);
  bytes.insert(bytes.end(), transformBytes, transformBytes + sizeof(double) * 16);
  bytes.insert(bytes.end(), labelMap.begin(), labelMap.end());

  vtkDentalAtomicFileWriter* writer = vtkDentalAtomicFileWriter::New();
  const bool ok = writer->WriteAtomic(path, bytes);
  if (!ok)
  {
    this->LastErrorMessage = writer->GetLastErrorMessage();
  }
  writer->Delete();
  return ok;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalSegmentationModuleLogic::LoadMask(
  const std::string& path, std::vector<unsigned char>& labelMap,
  int dims[3], double spacing[3], double originRAS[3], double ijkToRAS[16]) const
{
  std::ifstream in(path, std::ios::binary);
  if (!in)
  {
    this->LastErrorMessage = "Cannot open mask file: " + path;
    return false;
  }
  char magic[8];
  in.read(magic, 8);
  if (!in || std::memcmp(magic, "TSDMASK1", 8) != 0)
  {
    this->LastErrorMessage = "Not a TimStudio mask file: " + path;
    return false;
  }
  in.read(reinterpret_cast<char*>(dims), sizeof(int) * 3);
  in.read(reinterpret_cast<char*>(spacing), sizeof(double) * 3);
  in.read(reinterpret_cast<char*>(originRAS), sizeof(double) * 3);
  in.read(reinterpret_cast<char*>(ijkToRAS), sizeof(double) * 16);
  if (!in)
  {
    this->LastErrorMessage = "Truncated mask header: " + path;
    return false;
  }
  const size_t expected = static_cast<size_t>(dims[0]) * dims[1] * dims[2];
  labelMap.resize(expected);
  in.read(reinterpret_cast<char*>(labelMap.data()),
          static_cast<std::streamsize>(expected));
  if (!in || static_cast<size_t>(in.gcount()) != expected)
  {
    this->LastErrorMessage = "Mask voxel data incomplete: " + path;
    return false;
  }
  return true;
}