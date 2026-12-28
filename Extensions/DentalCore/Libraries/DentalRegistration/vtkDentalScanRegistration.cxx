#include "vtkDentalScanRegistration.h"

#include <vtkMath.h>

#include <algorithm>
#include <cmath>
#include <limits>

vtkStandardNewMacro(vtkDentalScanRegistration);

//----------------------------------------------------------------------------
vtkDentalScanRegistration::vtkDentalScanRegistration()
{
  for (int i = 0; i < 16; ++i)
  {
    this->OriginalTransform[i] = 0.0;
  }
  this->OriginalTransform[0] = this->OriginalTransform[5] =
    this->OriginalTransform[10] = this->OriginalTransform[15] = 1.0;
}

//----------------------------------------------------------------------------
vtkDentalScanRegistration::~vtkDentalScanRegistration() = default;

//----------------------------------------------------------------------------
void vtkDentalScanRegistration::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "MovingPoints: " << this->MovingPoints.size() / 3 << "\n";
  os << indent << "FixedPoints: " << this->FixedPoints.size() / 3 << "\n";
  os << indent << "LandmarkPairs: " << this->LandmarkMoving.size() / 3 << "\n";
  os << indent << "IndependentFiducials: " << this->IndependentMoving.size() / 3 << "\n";
  os << indent << "IndependentErrorMM: " << this->IndependentErrorMM << "\n";
}

//----------------------------------------------------------------------------
void vtkDentalScanRegistration::SetMovingPoints(const std::vector<double>& points)
{
  this->MovingPoints = points;
}

//----------------------------------------------------------------------------
void vtkDentalScanRegistration::SetFixedPoints(const std::vector<double>& points)
{
  this->FixedPoints = points;
}

//----------------------------------------------------------------------------
void vtkDentalScanRegistration::AddLandmarkPair(const double moving[3], const double fixed[3])
{
  this->LandmarkMoving.insert(this->LandmarkMoving.end(), moving, moving + 3);
  this->LandmarkFixed.insert(this->LandmarkFixed.end(), fixed, fixed + 3);
}

//----------------------------------------------------------------------------
void vtkDentalScanRegistration::AddIndependentFiducial(const double moving[3], const double fixed[3])
{
  this->IndependentMoving.insert(this->IndependentMoving.end(), moving, moving + 3);
  this->IndependentFixed.insert(this->IndependentFixed.end(), fixed, fixed + 3);
}

//----------------------------------------------------------------------------
bool vtkDentalScanRegistration::LandmarkAlign(const std::vector<double>& /*moving*/,
                                              const std::vector<double>& /*fixed*/,
                                              const std::vector<double>& movingPairs,
                                              const std::vector<double>& fixedPairs,
                                              double transform[16])
{
  const size_t n = movingPairs.size() / 3;
  if (n < 3 || fixedPairs.size() != movingPairs.size())
  {
    this->LastErrorMessage = "At least 3 landmark pairs are required for rigid alignment.";
    return false;
  }

  // Centroids.
  double cm[3] = { 0.0, 0.0, 0.0 };
  double cf[3] = { 0.0, 0.0, 0.0 };
  for (size_t i = 0; i < n; ++i)
  {
    for (int k = 0; k < 3; ++k)
    {
      cm[k] += movingPairs[i * 3 + k];
      cf[k] += fixedPairs[i * 3 + k];
    }
  }
  for (int k = 0; k < 3; ++k)
  {
    cm[k] /= static_cast<double>(n);
    cf[k] /= static_cast<double>(n);
  }

  // Covariance H = sum (m - cm) x (f - cf)^T, then SVD-free Kabsch via
  // quaternion extraction from the symmetric matrix (Aring et al.).
  double H[3][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
  for (size_t i = 0; i < n; ++i)
  {
    const double d[3] = {
      movingPairs[i * 3] - cm[0], movingPairs[i * 3 + 1] - cm[1], movingPairs[i * 3 + 2] - cm[2] };
    const double e[3] = {
      fixedPairs[i * 3] - cf[0], fixedPairs[i * 3 + 1] - cf[1], fixedPairs[i * 3 + 2] - cf[2] };
    for (int r = 0; r < 3; ++r)
    {
      for (int c = 0; c < 3; ++c)
      {
        H[r][c] += d[r] * e[c];
      }
    }
  }

  // Symmetric 4x4 Kabsch matrix; eigen decomposition gives the rotation
  // quaternion directly (no separate SVD needed).
  double kabsch[4][4] = {
    { H[0][0] + H[1][1] + H[2][2], H[1][0] + H[0][1], H[2][0] + H[0][2], H[2][1] + H[1][2] },
    { H[1][0] + H[0][1], H[0][0] - H[1][1] - H[2][2], H[1][2] + H[2][1], H[0][2] - H[2][0] },
    { H[2][0] + H[0][2], H[1][2] + H[2][1], H[1][1] - H[0][0] - H[2][2], H[0][1] - H[1][0] },
    { H[2][1] + H[1][2], H[0][2] - H[2][0], H[0][1] - H[1][0], H[2][2] - H[0][0] - H[1][1] } };

  double eigenvalues[4];
  double eigenvectors[4][4];
  vtkMath::SymmetricEigenAnalysis(4, &kabsch[0][0], eigenvalues, &eigenvectors[0][0]);

  // Largest eigenvalue's eigenvector is the rotation quaternion (w, x, y, z).
  int best = 0;
  for (int i = 1; i < 4; ++i)
  {
    if (eigenvalues[i] > eigenvalues[best])
    {
      best = i;
    }
  }
  double q[4] = { eigenvectors[best][0], eigenvectors[best][1],
                 eigenvectors[best][2], eigenvectors[best][3] };
  const double norm = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
  if (norm <= vtkMath::DoubleEpsilon())
  {
    this->LastErrorMessage = "Degenerate landmark configuration; cannot align.";
    return false;
  }
  for (int k = 0; k < 4; ++k)
  {
    q[k] /= norm;
  }

  // Quaternion -> rotation matrix (column-major 4x4, translation = cf - R*cm).
  const double w = q[0], x = q[1], y = q[2], z = q[3];
  double R[9] = {
    1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w),
    2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w),
    2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) };

  for (int i = 0; i < 16; ++i)
  {
    transform[i] = 0.0;
  }
  for (int r = 0; r < 3; ++r)
  {
    for (int c = 0; c < 3; ++c)
    {
      transform[c * 4 + r] = R[r * 3 + c];
    }
    transform[3 * 4 + r] = cf[r];
    for (int k = 0; k < 3; ++k)
    {
      transform[3 * 4 + r] -= transform[k * 4 + r] * cm[k];
    }
  }
  transform[15] = 1.0;
  return true;
}

//----------------------------------------------------------------------------
void vtkDentalScanRegistration::ICPStep(const std::vector<double>& moving,
                                        const std::vector<double>& fixed,
                                        double transform[16], int iterations)
{
  if (moving.size() < 3 || fixed.size() < 3 || moving.size() % 3 != 0 || fixed.size() % 3 != 0)
  {
    return;
  }
  // Extract rotation and translation from the current transform.
  double R[3][3], t[3];
  for (int r = 0; r < 3; ++r)
  {
    for (int c = 0; c < 3; ++c)
    {
      R[r][c] = transform[c * 4 + r];
    }
    t[r] = transform[3 * 4 + r];
  }

  for (int iter = 0; iter < iterations; ++iter)
  {
    // Transform moving points.
    std::vector<double> moved(moving.size());
    for (size_t i = 0; i + 2 < moving.size(); i += 3)
    {
      for (int r = 0; r < 3; ++r)
      {
        moved[i + r] = R[r][0] * moving[i] + R[r][1] * moving[i + 1] + R[r][2] * moving[i + 2] + t[r];
      }
    }

    // Nearest-point correspondences (brute force; production uses KD-tree).
    std::vector<double> pairsMoving, pairsFixed;
    for (size_t i = 0; i + 2 < moved.size(); i += 3)
    {
      double bestDistSq = std::numeric_limits<double>::max();
      int bestJ = -1;
      for (size_t j = 0; j + 2 < fixed.size(); j += 3)
      {
        const double dx = moved[i] - fixed[j];
        const double dy = moved[i + 1] - fixed[j + 1];
        const double dz = moved[i + 2] - fixed[j + 2];
        const double d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < bestDistSq)
        {
          bestDistSq = d2;
          bestJ = static_cast<int>(j);
        }
      }
      if (bestJ >= 0 && bestDistSq < 25.0) // reject correspondences > 5 mm
      {
        pairsMoving.insert(pairsMoving.end(), { moved[i], moved[i + 1], moved[i + 2] });
        pairsFixed.insert(pairsFixed.end(), { fixed[bestJ], fixed[bestJ + 1], fixed[bestJ + 2] });
      }
    }
    if (pairsMoving.size() < 9)
    {
      break; // insufficient overlap; keep previous transform
    }

    // Rigid update from the correspondences (centroid + Kabsch without SVD:
    // reuse the quaternion path through LandmarkAlign on the pairs).
    double update[16];
    std::vector<double> identityMoving(pairsMoving.begin(), pairsMoving.end());
    // LandmarkAlign expects (moving, fixed, movingPairs, fixedPairs); the
    // moved points already correspond to fixed points, so aligning the
    // moved set onto the fixed set yields the incremental transform.
    if (this->LandmarkAlign(moved, fixed, pairsMoving, pairsFixed, update))
    {
      // Compose: transform = update * transform.
      double composed[16];
      for (int r = 0; r < 4; ++r)
      {
        for (int c = 0; c < 4; ++c)
        {
          composed[c * 4 + r] = 0.0;
          for (int k = 0; k < 4; ++k)
          {
            composed[c * 4 + r] += update[k * 4 + r] * transform[c * 4 + k];
          }
        }
      }
      for (int i = 0; i < 16; ++i)
      {
        transform[i] = composed[i];
      }
      for (int r = 0; r < 3; ++r)
      {
        for (int c = 0; c < 3; ++c)
        {
          R[r][c] = transform[c * 4 + r];
        }
        t[r] = transform[3 * 4 + r];
      }
    }
    else
    {
      break;
    }
  }
}

//----------------------------------------------------------------------------
bool vtkDentalScanRegistration::Register(double resultingTransform[16])
{
  if (this->MovingPoints.size() < 3 || this->FixedPoints.size() < 3)
  {
    this->LastErrorMessage = "Moving and fixed point sets must not be empty.";
    return false;
  }
  if (this->LandmarkMoving.size() < 9)
  {
    this->LastErrorMessage = "At least 3 landmark pairs are required before registration.";
    return false;
  }

  // Keep the original transform so the result can be undone.
  for (int i = 0; i < 16; ++i)
  {
    this->OriginalTransform[i] = resultingTransform[i];
  }

  if (!this->LandmarkAlign(this->MovingPoints, this->FixedPoints,
                           this->LandmarkMoving, this->LandmarkFixed, resultingTransform))
  {
    return false;
  }

  this->ICPStep(this->MovingPoints, this->FixedPoints, resultingTransform, 20);

  // Measure error on independent fiducials.
  this->IndependentErrorMM = -1.0;
  if (this->IndependentMoving.size() == this->IndependentFixed.size() && !this->IndependentMoving.empty())
  {
    double sumSq = 0.0;
    size_t count = 0;
    for (size_t i = 0; i + 2 < this->IndependentMoving.size(); i += 3)
    {
      const double* m = &this->IndependentMoving[i];
      double p[3];
      for (int r = 0; r < 3; ++r)
      {
        p[r] = resultingTransform[r * 4] * m[0] + resultingTransform[4 + r] * m[1] +
               resultingTransform[8 + r] * m[2] + resultingTransform[12 + r];
      }
      const double* f = &this->IndependentFixed[i];
      const double dx = p[0] - f[0], dy = p[1] - f[1], dz = p[2] - f[2];
      sumSq += dx * dx + dy * dy + dz * dz;
      ++count;
    }
    if (count > 0)
    {
      this->IndependentErrorMM = std::sqrt(sumSq / static_cast<double>(count));
    }
  }
  return true;
}

//----------------------------------------------------------------------------
void vtkDentalScanRegistration::Undo()
{
  // Nothing to do beyond exposing OriginalTransform; provided for symmetry
  // with the caller workflow (restore before applying a new registration).
}