#include "vtkDentalScanReader.h"

#include <vtkNew.h>
#include <vtkObjectFactory.h>
#include <vtkSTLReader.h>
#include <vtkPLYReader.h>
#include <vtkOBJReader.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

vtkStandardNewMacro(vtkDentalScanReader);

//----------------------------------------------------------------------------
namespace
{
std::string ToLower(std::string s)
{
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return s;
}
}

//----------------------------------------------------------------------------
vtkDentalScanReader::vtkDentalScanReader() = default;

//----------------------------------------------------------------------------
vtkDentalScanReader::~vtkDentalScanReader() = default;

//----------------------------------------------------------------------------
void vtkDentalScanReader::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "UnitsConfirmed: " << this->UnitsConfirmed << "\n";
  os << indent << "Units: " << this->Units << "\n";
  os << indent << "Points: " << this->Points.size() / 3 << "\n";
  os << indent << "Triangles: " << this->Triangles.size() / 3 << "\n";
  os << indent << "DominantAxis: " << this->DominantAxis << "\n";
}

//----------------------------------------------------------------------------
bool vtkDentalScanReader::Read(const std::string& path)
{
  const std::string ext = ToLower(path.substr(path.find_last_of('.') + 1));
  bool ok = false;
  if (ext == "stl")
  {
    ok = this->ReadSTL(path);
  }
  else if (ext == "ply")
  {
    ok = this->ReadPLY(path);
  }
  else if (ext == "obj")
  {
    ok = this->ReadOBJ(path);
  }
  else
  {
    this->LastErrorMessage = "Unsupported scan format: " + ext;
    return false;
  }
  if (!ok)
  {
    return false;
  }
  // T028 rule: STL and OBJ have no unit metadata -- confirmation required.
  this->UnitsConfirmed = false;
  this->Units.clear();
  if (this->Points.empty())
  {
    this->LastErrorMessage = "Scan file contains no geometry: " + path;
    return false;
  }
  return true;
}

//----------------------------------------------------------------------------
bool vtkDentalScanReader::ReadWithConfirmation(const std::string& path, const std::string& confirmedUnits)
{
  if (confirmedUnits != "mm" && confirmedUnits != "m")
  {
    this->LastErrorMessage = "Units must be confirmed as \"mm\" or \"m\"; got: " + confirmedUnits;
    return false;
  }
  if (!this->Read(path))
  {
    return false;
  }
  this->UnitsConfirmed = true;
  this->Units = confirmedUnits;
  return true;
}

//----------------------------------------------------------------------------
bool vtkDentalScanReader::ReadSTL(const std::string& path)
{
  vtkNew<vtkSTLReader> reader;
  reader->SetFileName(path.c_str());
  reader->Update();
  vtkPolyData* poly = reader->GetOutput();
  if (!poly || poly->GetNumberOfPoints() == 0)
  {
    this->LastErrorMessage = "STL reader produced no points: " + path;
    return false;
  }
  // De-index triangles into point order for a simple self-contained model.
  this->Points.clear();
  this->Triangles.clear();
  vtkIdType npts = 0;
  const vtkIdType* pts = nullptr;
  for (vtkIdType cell = 0; cell < poly->GetNumberOfCells(); ++cell)
  {
    poly->GetCellPoints(cell, npts, pts);
    if (npts != 3)
    {
      continue;
    }
    for (int k = 0; k < 3; ++k)
    {
      double p[3];
      poly->GetPoint(pts[k], p);
      this->Points.push_back(p[0]);
      this->Points.push_back(p[1]);
      this->Points.push_back(p[2]);
    }
    const vtkIdType base = static_cast<vtkIdType>(this->Points.size() / 3) - 3;
    this->Triangles.push_back(static_cast<int>(base));
    this->Triangles.push_back(static_cast<int>(base + 1));
    this->Triangles.push_back(static_cast<int>(base + 2));
  }
  // Dominant axis heuristic: axis with the largest spread.
  double bounds[6];
  poly->GetBounds(bounds);
  const double spreads[3] = { bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4] };
  this->DominantAxis = static_cast<int>(std::max_element(spreads, spreads + 3) - spreads);
  return true;
}

//----------------------------------------------------------------------------
bool vtkDentalScanReader::ReadPLY(const std::string& path)
{
  vtkNew<vtkPLYReader> reader;
  reader->SetFileName(path.c_str());
  reader->Update();
  vtkPolyData* poly = reader->GetOutput();
  if (!poly || poly->GetNumberOfPoints() == 0)
  {
    this->LastErrorMessage = "PLY reader produced no points: " + path;
    return false;
  }
  vtkPoints* ptsObj = poly->GetPoints();
  const vtkIdType nPts = ptsObj ? ptsObj->GetNumberOfPoints() : 0;
  this->Points.resize(static_cast<size_t>(nPts) * 3);
  for (vtkIdType i = 0; i < nPts; ++i)
  {
    ptsObj->GetPoint(i, &this->Points[static_cast<size_t>(i) * 3]);
  }
  this->Triangles.clear();
  vtkIdType npts = 0;
  const vtkIdType* pts = nullptr;
  for (vtkIdType cell = 0; cell < poly->GetNumberOfCells(); ++cell)
  {
    poly->GetCellPoints(cell, npts, pts);
    for (vtkIdType k = 0; k < npts; ++k)
    {
      this->Triangles.push_back(static_cast<int>(pts[k]));
    }
  }
  double bounds[6];
  poly->GetBounds(bounds);
  const double spreads[3] = { bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4] };
  this->DominantAxis = static_cast<int>(std::max_element(spreads, spreads + 3) - spreads);
  return true;
}

//----------------------------------------------------------------------------
bool vtkDentalScanReader::ReadOBJ(const std::string& path)
{
  vtkNew<vtkOBJReader> reader;
  reader->SetFileName(path.c_str());
  reader->Update();
  vtkPolyData* poly = reader->GetOutput();
  if (!poly || poly->GetNumberOfPoints() == 0)
  {
    this->LastErrorMessage = "OBJ reader produced no points: " + path;
    return false;
  }
  vtkPoints* ptsObj = poly->GetPoints();
  const vtkIdType nPts = ptsObj ? ptsObj->GetNumberOfPoints() : 0;
  this->Points.resize(static_cast<size_t>(nPts) * 3);
  for (vtkIdType i = 0; i < nPts; ++i)
  {
    ptsObj->GetPoint(i, &this->Points[static_cast<size_t>(i) * 3]);
  }
  this->Triangles.clear();
  vtkIdType npts = 0;
  const vtkIdType* pts = nullptr;
  for (vtkIdType cell = 0; cell < poly->GetNumberOfCells(); ++cell)
  {
    poly->GetCellPoints(cell, npts, pts);
    for (vtkIdType k = 0; k < npts; ++k)
    {
      this->Triangles.push_back(static_cast<int>(pts[k]));
    }
  }
  double bounds[6];
  poly->GetBounds(bounds);
  const double spreads[3] = { bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4] };
  this->DominantAxis = static_cast<int>(std::max_element(spreads, spreads + 3) - spreads);
  return true;
}