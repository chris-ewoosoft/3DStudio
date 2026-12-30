#include "vtkDentalClearance.h"

#include <vtkMath.h>
#include <vtkObjectFactory.h>

#include <algorithm>
#include <cmath>
#include <limits>

vtkStandardNewMacro(vtkDentalClearance);

//----------------------------------------------------------------------------
vtkDentalClearance::vtkDentalClearance()
{
  for (int i = 0; i < 16; ++i)
  {
    this->Placement[i] = 0.0;
  }
  // Identity placement.
  this->Placement[0] = this->Placement[5] = this->Placement[10] = this->Placement[15] = 1.0;
}

//----------------------------------------------------------------------------
vtkDentalClearance::~vtkDentalClearance() = default;

//----------------------------------------------------------------------------
void vtkDentalClearance::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "ImplantPointsLocal: " << this->ImplantPointsLocal.size() / 3 << " points\n";
  os << indent << "ReferencePointsWorld: " << this->ReferencePointsWorld.size() / 3 << " points\n";
  os << indent << "ReferenceTriangles: " << this->ReferenceTriangles.size() / 3 << " triangles\n";
}

//----------------------------------------------------------------------------
void vtkDentalClearance::SetImplantSurface(const std::vector<double>& pointsLocal, const double placement[16])
{
  this->ImplantPointsLocal = pointsLocal;
  for (int i = 0; i < 16; ++i)
  {
    this->Placement[i] = placement[i];
  }
}

//----------------------------------------------------------------------------
void vtkDentalClearance::SetReferenceSurface(const std::vector<double>& worldPoints,
                                             const std::vector<int>& triangleIndices)
{
  this->ReferencePointsWorld = worldPoints;
  this->ReferenceTriangles = triangleIndices;
}

//----------------------------------------------------------------------------
double vtkDentalClearance::PointToSegmentDistanceMM(const double point[3],
                                                    const double a[3], const double b[3])
{
  const double abx = b[0] - a[0];
  const double aby = b[1] - a[1];
  const double abz = b[2] - a[2];
  const double apx = point[0] - a[0];
  const double apy = point[1] - a[1];
  const double apz = point[2] - a[2];
  const double abLenSq = abx * abx + aby * aby + abz * abz;
  double t = 0.0;
  if (abLenSq > std::numeric_limits<double>::epsilon())
  {
    t = (apx * abx + apy * aby + apz * abz) / abLenSq;
    t = std::min(1.0, std::max(0.0, t));
  }
  const double cx = a[0] + t * abx - point[0];
  const double cy = a[1] + t * aby - point[1];
  const double cz = a[2] + t * abz - point[2];
  return std::sqrt(cx * cx + cy * cy + cz * cz);
}

//----------------------------------------------------------------------------
double vtkDentalClearance::MinPointSetDistanceMM(const std::vector<double>& a,
                                                 const std::vector<double>& b)
{
  double best = std::numeric_limits<double>::max();
  if (a.size() < 3 || b.size() < 3 || (a.size() % 3) != 0 || (b.size() % 3) != 0)
  {
    return best;
  }
  for (size_t i = 0; i + 2 < a.size(); i += 3)
  {
    const double pa[3] = { a[i], a[i + 1], a[i + 2] };
    for (size_t j = 0; j + 2 < b.size(); j += 3)
    {
      const double pb[3] = { b[j], b[j + 1], b[j + 2] };
      const double dx = pa[0] - pb[0];
      const double dy = pa[1] - pb[1];
      const double dz = pa[2] - pb[2];
      const double d2 = dx * dx + dy * dy + dz * dz;
      if (d2 < best)
      {
        best = d2;
      }
    }
  }
  return best == std::numeric_limits<double>::max() ? best : std::sqrt(best);
}

//----------------------------------------------------------------------------
bool vtkDentalClearance::SegmentsIntersect(const double a0[3], const double a1[3],
                                           const double b0[3], const double b1[3],
                                           double toleranceMM)
{
  // Bounding-box overlap test first (cheap rejection), then segment distance.
  const double lo[3] = {
    std::min({ a0[0], a1[0], b0[0], b1[0] }),
    std::min({ a0[1], a1[1], b0[1], b1[1] }),
    std::min({ a0[2], a1[2], b0[2], b1[2] }) };
  const double hi[3] = {
    std::max({ a0[0], a1[0], b0[0], b1[0] }),
    std::max({ a0[1], a1[1], b0[1], b1[1] }),
    std::max({ a0[2], a1[2], b0[2], b1[2] }) };
  for (int i = 0; i < 3; ++i)
  {
    if (lo[i] - toleranceMM > hi[i] + toleranceMM)
    {
      return false;
    }
  }
  // Sample-based closest approach between the two segments: compare the four
  // endpoint-to-segment distances; touching or crossing yields ~0.
  const double d = std::min({
    PointToSegmentDistanceMM(a0, b0, b1),
    PointToSegmentDistanceMM(a1, b0, b1),
    PointToSegmentDistanceMM(b0, a0, a1),
    PointToSegmentDistanceMM(b1, a0, a1) });
  return d <= toleranceMM;
}

//----------------------------------------------------------------------------
vtkDentalClearance::Result vtkDentalClearance::EvaluateClearance() const
{
  Result result;
  result.MinClearanceMM = std::numeric_limits<double>::max();
  result.Intersects = false;

  if (this->ImplantPointsLocal.size() < 3 || (this->ImplantPointsLocal.size() % 3) != 0)
  {
    result.Status = InvalidInput;
    result.Message = "Implant surface is empty or malformed.";
    this->LastErrorMessage = result.Message;
    return result;
  }
  if (this->ReferencePointsWorld.size() < 3 || (this->ReferencePointsWorld.size() % 3) != 0)
  {
    result.Status = InsufficientData;
    result.Message = "Reference surface is empty; cannot evaluate clearance.";
    this->LastErrorMessage = result.Message;
    return result;
  }

  // Transform implant points into the world frame.
  std::vector<double> implantWorld;
  implantWorld.reserve(this->ImplantPointsLocal.size());
  for (size_t i = 0; i + 2 < this->ImplantPointsLocal.size(); i += 3)
  {
    const double* p = &this->ImplantPointsLocal[i];
    implantWorld.push_back(this->Placement[0] * p[0] + this->Placement[4] * p[1] + this->Placement[8] * p[2] + this->Placement[12]);
    implantWorld.push_back(this->Placement[1] * p[0] + this->Placement[5] * p[1] + this->Placement[9] * p[2] + this->Placement[13]);
    implantWorld.push_back(this->Placement[2] * p[0] + this->Placement[6] * p[1] + this->Placement[10] * p[2] + this->Placement[14]);
  }

  result.MinClearanceMM = MinPointSetDistanceMM(implantWorld, this->ReferencePointsWorld);

  const bool hasTriangles = (this->ReferenceTriangles.size() >= 3) && (this->ReferenceTriangles.size() % 3) == 0;
  if (!hasTriangles)
  {
    result.Status = InsufficientData;
    result.Message = "Clearance computed from point sets only; reference surface has no "
                    "triangle connectivity, so intersection could NOT be evaluated. "
                    "Do not treat this as a safety conclusion.";
    this->LastErrorMessage = result.Message;
    return result;
  }

  // Triangle-intersection check against implant outline edges.
  const double tol = 1e-6; // mm
  bool intersects = false;
  for (size_t tri = 0; tri + 2 < this->ReferenceTriangles.size() && !intersects; tri += 3)
  {
    const int i0 = this->ReferenceTriangles[tri];
    const int i1 = this->ReferenceTriangles[tri + 1];
    const int i2 = this->ReferenceTriangles[tri + 2];
    if (i0 < 0 || i1 < 0 || i2 < 0)
    {
      continue;
    }
    const size_t n = this->ReferencePointsWorld.size() / 3;
    if (static_cast<size_t>(i0) >= n || static_cast<size_t>(i1) >= n || static_cast<size_t>(i2) >= n)
    {
      continue;
    }
    const double* t0 = &this->ReferencePointsWorld[i0 * 3];
    const double* t1 = &this->ReferencePointsWorld[i1 * 3];
    const double* t2 = &this->ReferencePointsWorld[i2 * 3];
    for (size_t e = 0; e + 5 < implantWorld.size() && !intersects; e += 3)
    {
      // Implant polygon edge (p_e -> p_e+1) vs each reference triangle edge.
      const double* p0 = &implantWorld[e];
      const double* p1 = &implantWorld[(e + 3) % implantWorld.size()];
      intersects =
        SegmentsIntersect(p0, p1, t0, t1, tol) ||
        SegmentsIntersect(p0, p1, t1, t2, tol) ||
        SegmentsIntersect(p0, p1, t2, t0, tol);
    }
  }

  result.Intersects = intersects;
  result.Status = Ok;
  result.Message = intersects
    ? "Implant surface intersects the reference surface."
    : "No intersection detected between sampled surfaces; verify mesh resolution.";
  this->LastErrorMessage = result.Message;
  return result;
}