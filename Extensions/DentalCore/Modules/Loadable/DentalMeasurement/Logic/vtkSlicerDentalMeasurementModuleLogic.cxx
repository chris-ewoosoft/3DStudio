#include "vtkSlicerDentalMeasurementModuleLogic.h"

#include <vtkMath.h>
#include <vtkObjectFactory.h>

#include <cmath>
#include <limits>

vtkStandardNewMacro(vtkSlicerDentalMeasurementModuleLogic);

vtkSlicerDentalMeasurementModuleLogic::vtkSlicerDentalMeasurementModuleLogic() = default;

vtkSlicerDentalMeasurementModuleLogic::~vtkSlicerDentalMeasurementModuleLogic() = default;

void vtkSlicerDentalMeasurementModuleLogic::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  if (!this->LastErrorMessage.empty())
  {
    os << indent << "LastError: " << this->LastErrorMessage << "\n";
  }
}

double vtkSlicerDentalMeasurementModuleLogic::PolylineLengthMM(const std::vector<double>& pointsRAS) const
{
  this->LastErrorMessage.clear();
  if (pointsRAS.size() < 6 || pointsRAS.size() % 3 != 0)
  {
    this->LastErrorMessage = "Polyline needs at least 2 valid points.";
    return -1.0;
  }
  double total = 0.0;
  for (size_t i = 3; i < pointsRAS.size(); i += 3)
  {
    const double dx = pointsRAS[i] - pointsRAS[i - 3];
    const double dy = pointsRAS[i + 1] - pointsRAS[i - 2];
    const double dz = pointsRAS[i + 2] - pointsRAS[i - 1];
    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz))
    {
      this->LastErrorMessage = "Polyline contains non-finite values.";
      return -1.0;
    }
    total += std::sqrt(dx * dx + dy * dy + dz * dz);
  }
  return total;
}

double vtkSlicerDentalMeasurementModuleLogic::AngleAtVertexDeg(const double a[3], const double b[3], const double c[3]) const
{
  this->LastErrorMessage.clear();
  if (a == nullptr || b == nullptr || c == nullptr)
  {
    this->LastErrorMessage = "Null point.";
    return -1.0;
  }
  for (int i = 0; i < 3; ++i)
  {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i]) || !std::isfinite(c[i]))
    {
      this->LastErrorMessage = "Non-finite point.";
      return -1.0;
    }
  }
  const double u[3] = { a[0] - b[0], a[1] - b[1], a[2] - b[2] };
  const double v[3] = { c[0] - b[0], c[1] - b[1], c[2] - b[2] };
  const double lu = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
  const double lv = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  if (lu < std::numeric_limits<double>::epsilon() || lv < std::numeric_limits<double>::epsilon())
  {
    this->LastErrorMessage = "Degenerate angle (coincident points).";
    return -1.0;
  }
  double cosv = (u[0] * v[0] + u[1] * v[1] + u[2] * v[2]) / (lu * lv);
  if (cosv > 1.0) { cosv = 1.0; }
  if (cosv < -1.0) { cosv = -1.0; }
  return vtkMath::DegreesFromRadians(std::acos(cosv));
}

double vtkSlicerDentalMeasurementModuleLogic::PolygonAreaMM2(const std::vector<double>& pointsRAS) const
{
  this->LastErrorMessage.clear();
  if (pointsRAS.size() < 9 || pointsRAS.size() % 3 != 0)
  {
    this->LastErrorMessage = "Polygon needs at least 3 valid points.";
    return -1.0;
  }
  const size_t n = pointsRAS.size() / 3;
  // Newell's method: normal = sum over edges of (p_i x p_{i+1}).
  double normal[3] = { 0.0, 0.0, 0.0 };
  for (size_t i = 0; i < n; ++i)
  {
    const size_t j = (i + 1) % n;
    const double* pi = &pointsRAS[i * 3];
    const double* pj = &pointsRAS[j * 3];
    normal[0] += (pi[1] - pj[1]) * (pi[2] + pj[2]);
    normal[1] += (pi[2] - pj[2]) * (pi[0] + pj[0]);
    normal[2] += (pi[0] - pj[0]) * (pi[1] + pj[1]);
    for (int c = 0; c < 3; ++c)
    {
      if (!std::isfinite(pi[c]) || !std::isfinite(pj[c]))
      {
        this->LastErrorMessage = "Polygon contains non-finite values.";
        return -1.0;
      }
    }
  }
  const double len = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
  if (len < std::numeric_limits<double>::epsilon())
  {
    this->LastErrorMessage = "Degenerate polygon (zero area normal).";
    return -1.0;
  }
  // |Newell normal| equals twice the polygon area for planar polygons.
  return 0.5 * len;
}

double vtkSlicerDentalMeasurementModuleLogic::PointToSegmentDistanceMM(const double p[3], const double a[3], const double b[3]) const
{
  this->LastErrorMessage.clear();
  if (p == nullptr || a == nullptr || b == nullptr)
  {
    this->LastErrorMessage = "Null point.";
    return -1.0;
  }
  for (int i = 0; i < 3; ++i)
  {
    if (!std::isfinite(p[i]) || !std::isfinite(a[i]) || !std::isfinite(b[i]))
    {
      this->LastErrorMessage = "Non-finite point.";
      return -1.0;
    }
  }
  const double ab[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
  const double ap[3] = { p[0] - a[0], p[1] - a[1], p[2] - a[2] };
  const double lab2 = ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2];
  if (lab2 < std::numeric_limits<double>::epsilon() * std::numeric_limits<double>::epsilon())
  {
    // a == b: distance to the point.
    return std::sqrt(ap[0] * ap[0] + ap[1] * ap[1] + ap[2] * ap[2]);
  }
  double t = (ap[0] * ab[0] + ap[1] * ab[1] + ap[2] * ab[2]) / lab2;
  if (t < 0.0) { t = 0.0; }
  if (t > 1.0) { t = 1.0; }
  const double q[3] = { a[0] + t * ab[0], a[1] + t * ab[1], a[2] + t * ab[2] };
  const double dp[3] = { p[0] - q[0], p[1] - q[1], p[2] - q[2] };
  return std::sqrt(dp[0] * dp[0] + dp[1] * dp[1] + dp[2] * dp[2]);
}