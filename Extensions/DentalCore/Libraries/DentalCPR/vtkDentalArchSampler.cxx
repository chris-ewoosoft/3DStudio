#include "vtkDentalArchSampler.h"

#include <vtkMath.h>
#include <vtkPoints.h>
#include <vtkVersion.h>

#include <cmath>
#include <limits>

vtkStandardNewMacro(vtkDentalArchSampler);

namespace
{
const double DegenerateTolerance = 1e-6; // mm; points closer than this are duplicates
const int ArcLengthTableSize = 512;     // samples for the arc-length lookup table
}

vtkDentalArchSampler::vtkDentalArchSampler()
{
  this->SampleResolution = 500;
  this->ArchLength = 0.0;
}

vtkDentalArchSampler::~vtkDentalArchSampler() = default;

void vtkDentalArchSampler::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "SampleResolution: " << this->SampleResolution << "\n";
  os << indent << "ArchLength: " << this->ArchLength << "\n";
  os << indent << "ControlPoints: " << this->ControlPoints.size() / 3 << " points\n";
  if (!this->LastErrorMessage.empty())
  {
    os << indent << "LastError: " << this->LastErrorMessage << "\n";
  }
}

bool vtkDentalArchSampler::SetControlPoints(vtkPoints* controlPoints)
{
  this->ControlPoints.clear();
  this->ResetSpline();
  if (controlPoints == nullptr)
  {
    this->LastErrorMessage = "Control points object is null.";
    return false;
  }
  vtkIdType n = controlPoints->GetNumberOfPoints();
  this->ControlPoints.resize(static_cast<size_t>(n) * 3);
  for (vtkIdType i = 0; i < n; ++i)
  {
    double p[3];
    controlPoints->GetPoint(i, p);
    this->ControlPoints[static_cast<size_t>(i) * 3 + 0] = p[0];
    this->ControlPoints[static_cast<size_t>(i) * 3 + 1] = p[1];
    this->ControlPoints[static_cast<size_t>(i) * 3 + 2] = p[2];
  }
  std::string err;
  if (!this->ValidateArch(err))
  {
    return false;
  }
  return this->BuildSpline();
}

void vtkDentalArchSampler::SetControlPoints(const std::vector<double>& pointsXYZ)
{
  this->ControlPoints = pointsXYZ;
  this->ResetSpline();
  if (pointsXYZ.size() % 3 != 0)
  {
    this->LastErrorMessage = "Control point array size is not a multiple of 3.";
    return;
  }
  std::string err;
  if (!this->ValidateArch(err))
  {
    return;
  }
  if (!this->BuildSpline())
  {
    return;
  }
}

bool vtkDentalArchSampler::ValidateArch(std::string& errorString)
{
  errorString.clear();
  const size_t n = this->ControlPoints.size() / 3;
  if (n < 4)
  {
    errorString = "Arch needs at least 4 control points.";
    this->LastErrorMessage = errorString;
    return false;
  }
  for (size_t i = 0; i < this->ControlPoints.size(); ++i)
  {
    if (!std::isfinite(this->ControlPoints[i]))
    {
      errorString = "Arch control points contain non-finite values.";
      this->LastErrorMessage = errorString;
      return false;
    }
  }
  double length = 0.0;
  for (size_t i = 1; i < n; ++i)
  {
    const double* a = &this->ControlPoints[(i - 1) * 3];
    const double* b = &this->ControlPoints[i * 3];
    const double d = std::sqrt(
      (a[0] - b[0]) * (a[0] - b[0]) +
      (a[1] - b[1]) * (a[1] - b[1]) +
      (a[2] - b[2]) * (a[2] - b[2]));
    if (d < DegenerateTolerance)
    {
      errorString = "Arch contains duplicate consecutive control points.";
      this->LastErrorMessage = errorString;
      return false;
    }
    length += d;
  }
  if (length < DegenerateTolerance)
  {
    errorString = "Arch has zero length (degenerate).";
    this->LastErrorMessage = errorString;
    return false;
  }
  return true;
}

void vtkDentalArchSampler::ResetSpline()
{
  this->ArchLength = 0.0;
}

bool vtkDentalArchSampler::BuildSpline()
{
  // Build an arc-length lookup table over the Catmull-Rom spline parameter
  // u in [0, 1] (segment-wise uniform parameterization).
  const size_t n = this->ControlPoints.size() / 3;
  const int segments = static_cast<int>(n) - 1;
  if (segments < 1)
  {
    this->LastErrorMessage = "Arch has no segments.";
    return false;
  }
  this->ArchLength = 0.0;
  double prevPoint[3];
  this->EvaluateSpline(0.0, prevPoint, nullptr);
  for (int k = 1; k <= ArcLengthTableSize; ++k)
  {
    const double u = static_cast<double>(k) / ArcLengthTableSize;
    double p[3], t[3];
    this->EvaluateSpline(u, p, t);
    const double dx = p[0] - prevPoint[0];
    const double dy = p[1] - prevPoint[1];
    const double dz = p[2] - prevPoint[2];
    this->ArchLength += std::sqrt(dx * dx + dy * dy + dz * dz);
    prevPoint[0] = p[0];
    prevPoint[1] = p[1];
    prevPoint[2] = p[2];
  }
  if (this->ArchLength < DegenerateTolerance)
  {
    this->LastErrorMessage = "Spline has zero length after interpolation.";
    return false;
  }
  return true;
}

// Catmull-Rom evaluation. u in [0,1] maps over (n-1) segments; endpoints are
// duplicated virtually so the curve passes through the first/last control point.
bool vtkDentalArchSampler::EvaluateSpline(double u, double point[3], double tangent[3]) const
{
  const size_t n = this->ControlPoints.size() / 3;
  if (n < 4)
  {
    return false;
  }
  const int segments = static_cast<int>(n) - 1;
  double s = u * segments;
  if (s > static_cast<double>(segments))
  {
    s = static_cast<double>(segments);
  }
  if (s < 0.0)
  {
    s = 0.0;
  }
  int seg = static_cast<int>(s);
  if (seg >= segments)
  {
    seg = segments - 1;
  }
  const double t = s - seg;

  // Clamp segment endpoints for Catmull-Rom.
  int i0 = seg - 1; if (i0 < 0) { i0 = 0; }
  int i1 = seg;
  int i2 = seg + 1; if (i2 >= static_cast<int>(n)) { i2 = static_cast<int>(n) - 1; }
  int i3 = seg + 2; if (i3 >= static_cast<int>(n)) { i3 = static_cast<int>(n) - 1; }

  const double* p0 = &this->ControlPoints[static_cast<size_t>(i0) * 3];
  const double* p1 = &this->ControlPoints[static_cast<size_t>(i1) * 3];
  const double* p2 = &this->ControlPoints[static_cast<size_t>(i2) * 3];
  const double* p3 = &this->ControlPoints[static_cast<size_t>(i3) * 3];

  const double t2 = t * t;
  const double t3 = t2 * t;
  // Basis: h00, h10, h01, h11 (Catmull-Rom matrix form).
  const double h00 = 2.0 * t3 - 3.0 * t2 + 1.0;
  const double h10 = t3 - 2.0 * t2 + t;
  const double h01 = -2.0 * t3 + 3.0 * t2;
  const double h11 = t3 - t2;

  // Derivative basis.
  const double d00 = 6.0 * t2 - 6.0 * t;
  const double d10 = 3.0 * t2 - 4.0 * t + 1.0;
  const double d01 = -6.0 * t2 + 6.0 * t;
  const double d11 = 3.0 * t2 - 2.0 * t;

  for (int c = 0; c < 3; ++c)
  {
    if (point)
    {
      point[c] = h00 * p1[c] + h10 * (p2[c] - p1[c]) + h01 * p2[c] + h11 * (p3[c] - p2[c]);
    }
    if (tangent)
    {
      // Standard Catmull-Rom derivative (note the 0.5 factor is absorbed
      // because our parameter spans one full segment per unit s).
      tangent[c] = d00 * p1[c] + d10 * (p2[c] - p1[c]) + d01 * p2[c] + d11 * (p3[c] - p2[c]);
    }
  }
  if (tangent)
  {
    const double len = std::sqrt(tangent[0] * tangent[0] + tangent[1] * tangent[1] + tangent[2] * tangent[2]);
    if (len < DegenerateTolerance)
    {
      tangent[0] = tangent[1] = tangent[2] = 0.0;
    }
    else
    {
      tangent[0] /= len;
      tangent[1] /= len;
      tangent[2] /= len;
    }
  }
  return true;
}

double vtkDentalArchSampler::ArcLengthAt(double u) const
{
  // u in [0,1]; linear interpolation over the uniform lookup table.
  if (u <= 0.0)
  {
    return 0.0;
  }
  if (u >= 1.0)
  {
    return this->ArchLength;
  }
  const double pos = u * ArcLengthTableSize;
  const int idx = static_cast<int>(pos);
  const double frac = pos - idx;
  // Recompute partial arc length up to idx (cheap enough for 512 entries).
  const int segments = static_cast<int>(this->ControlPoints.size() / 3) - 1;
  double total = 0.0;
  double prevPoint[3];
  this->EvaluateSpline(0.0, prevPoint, nullptr);
  for (int k = 1; k <= idx; ++k)
  {
    const double uu = static_cast<double>(k) / ArcLengthTableSize;
    double p[3], t[3];
    this->EvaluateSpline(uu, p, t);
    const double dx = p[0] - prevPoint[0];
    const double dy = p[1] - prevPoint[1];
    const double dz = p[2] - prevPoint[2];
    total += std::sqrt(dx * dx + dy * dy + dz * dz);
    prevPoint[0] = p[0];
    prevPoint[1] = p[1];
    prevPoint[2] = p[2];
  }
  (void)segments;
  return total + frac * (this->ArchLength - total) / static_cast<double>(ArcLengthTableSize - idx);
}

int vtkDentalArchSampler::SampleArch(double stepMm, double thicknessMm,
  std::vector<double>& positions,
  std::vector<double>& tangents,
  std::vector<double>& normals,
  std::vector<double>& binormals)
{
  positions.clear();
  tangents.clear();
  normals.clear();
  binormals.clear();

  std::string err;
  if (!this->ValidateArch(err))
  {
    return 0;
  }
  if (this->ArchLength <= 0.0 && !this->BuildSpline())
  {
    return 0;
  }
  if (stepMm <= 0.0)
  {
    this->LastErrorMessage = "Step must be positive.";
    return 0;
  }
  if (thicknessMm < 0.0)
  {
    this->LastErrorMessage = "Thickness must be non-negative.";
    return 0;
  }

  const int count = static_cast<int>(this->ArchLength / stepMm) + 1;
  positions.reserve(static_cast<size_t>(count) * 3);
  tangents.reserve(static_cast<size_t>(count) * 3);
  normals.reserve(static_cast<size_t>(count) * 3);
  binormals.reserve(static_cast<size_t>(count) * 3);

  // Parallel-transport frame: start with an arbitrary normal perpendicular
  // to the initial tangent, then rotate the previous normal into the new
  // tangent plane at each step to keep the frame continuous.
  double prevTangent[3] = { 0.0, 0.0, 0.0 };
  double prevNormal[3] = { 0.0, 0.0, 0.0 };
  bool hasPrev = false;

  for (int k = 0; k < count; ++k)
  {
    const double targetLen = static_cast<double>(k) * stepMm;
    if (targetLen > this->ArchLength + DegenerateTolerance)
    {
      break;
    }
    // Invert arc length by bisection over u.
    double lo = 0.0, hi = 1.0;
    for (int iter = 0; iter < 40; ++iter)
    {
      const double mid = 0.5 * (lo + hi);
      const double l = this->ArcLengthAt(mid);
      if (l < targetLen)
      {
        lo = mid;
      }
      else
      {
        hi = mid;
      }
    }
    const double u = 0.5 * (lo + hi);
    double p[3], t[3];
    if (!this->EvaluateSpline(u, p, t))
    {
      this->LastErrorMessage = "Spline evaluation failed during sampling.";
      return 0;
    }
    const double tLen = std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2]);
    if (tLen < DegenerateTolerance)
    {
      this->LastErrorMessage = "Degenerate tangent at sample " + std::to_string(k) + ".";
      return 0;
    }

    double n[3];
    if (!hasPrev)
    {
      // Pick a seed normal not parallel to the tangent.
      double seed[3] = { 0.0, 0.0, 1.0 };
      if (std::fabs(t[2]) > 0.9)
      {
        seed[0] = 1.0; seed[1] = 0.0; seed[2] = 0.0;
      }
      // n = normalize(seed - (seed.t) t)
      const double dot = seed[0] * t[0] + seed[1] * t[1] + seed[2] * t[2];
      n[0] = seed[0] - dot * t[0];
      n[1] = seed[1] - dot * t[1];
      n[2] = seed[2] - dot * t[2];
    }
    else
    {
      // Parallel transport: project prevNormal onto plane perpendicular to t.
      const double dot = prevNormal[0] * t[0] + prevNormal[1] * t[1] + prevNormal[2] * t[2];
      n[0] = prevNormal[0] - dot * t[0];
      n[1] = prevNormal[1] - dot * t[1];
      n[2] = prevNormal[2] - dot * t[2];
    }
    const double nLen = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (nLen < DegenerateTolerance)
    {
      this->LastErrorMessage = "Degenerate normal at sample " + std::to_string(k) + ".";
      return 0;
    }
    n[0] /= nLen; n[1] /= nLen; n[2] /= nLen;

    double b[3];
    b[0] = t[1] * n[2] - t[2] * n[1];
    b[1] = t[2] * n[0] - t[0] * n[2];
    b[2] = t[0] * n[1] - t[1] * n[0];

    positions.push_back(p[0]); positions.push_back(p[1]); positions.push_back(p[2]);
    tangents.push_back(t[0]); tangents.push_back(t[1]); tangents.push_back(t[2]);
    normals.push_back(n[0]); normals.push_back(n[1]); normals.push_back(n[2]);
    binormals.push_back(b[0]); binormals.push_back(b[1]); binormals.push_back(b[2]);

    prevTangent[0] = t[0]; prevTangent[1] = t[1]; prevTangent[2] = t[2];
    prevNormal[0] = n[0]; prevNormal[1] = n[1]; prevNormal[2] = n[2];
    hasPrev = true;
  }
  (void)thicknessMm; // slab extent is applied by the reconstructor, not here
  return static_cast<int>(positions.size() / 3);
}