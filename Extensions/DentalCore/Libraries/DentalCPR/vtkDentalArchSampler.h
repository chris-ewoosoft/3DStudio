/**
 * @class   vtkDentalArchSampler
 * @brief   Spline interpolation along a dental arch curve (T015, plan 4.1).
 *
 * Samples a mandibular/maxillary arch defined by control points at constant
 * arc-length steps (mm), keeping a continuous local frame (tangent, normal,
 * binormal) suitable for orthogonal cross-section planes (CPR reconstruction).
 *
 * The sampler reports degenerate input (duplicate points, zero-length arch,
 * non-finite values) instead of producing garbage frames.
 */

#ifndef vtkDentalArchSampler_h
#define vtkDentalArchSampler_h

#include <vtkObject.h>
#include <vtkPoints.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkDentalCPRExport.h"

class VTK_DENTALCPR_EXPORT vtkDentalArchSampler : public vtkObject
{
public:
  static vtkDentalArchSampler* New();
  vtkTypeMacro(vtkDentalArchSampler, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Set the arch control points from a vtkPoints object (world mm).
  bool SetControlPoints(vtkPoints* controlPoints);
  void SetControlPoints(const std::vector<double>& pointsXYZ);

  /// Number of interpolation samples used internally (default 500).
  vtkSetMacro(SampleResolution, int);
  vtkGetMacro(SampleResolution, int);

  /// Total arch length in mm (arc length of the fitted spline).
  double GetArchLength() const { return this->ArchLength; }

  /// Validate the arch: returns false with a message if the control points
  /// are degenerate (too few, duplicates, zero length, non-finite).
  bool ValidateArch(std::string& errorString);

  /// Sample the arch at constant arc-length steps.
  /// stepMm: distance between consecutive samples along the curve (mm).
  /// thicknessMm: slab half-thickness around each sample (mm).
  /// For each sample k writes:
  ///   Position[k]  = point on the curve (mm)
  ///   Tangent[k]   = unit tangent (direction of travel)
  ///   Normal[k]    = unit normal (in-plane, toward arch interior)
  ///   Binormal[k]  = tangent x normal (unit)
  /// Returns the number of samples written; 0 on failure (see error message).
  int SampleArch(double stepMm, double thicknessMm,
    std::vector<double>& positions,
    std::vector<double>& tangents,
    std::vector<double>& normals,
    std::vector<double>& binormals);

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkDentalArchSampler();
  ~vtkDentalArchSampler() override;

  int SampleResolution;
  double ArchLength;
  std::vector<double> ControlPoints; // xyz triplets
  // Cumulative arc length (mm) at uniform parameter u_k = k / (ArcLengthTableSize - 1),
  // built once in BuildSpline() so ArcLengthAt() is O(1) instead of O(n) per call.
  std::vector<double> ArcLengthTable;
  std::string LastErrorMessage;

  // Internal spline helpers (Catmull-Rom over control points).
  bool BuildSpline();
  bool EvaluateSpline(double u, double point[3], double tangent[3]) const;
  double ArcLengthAt(double u) const;
  void ResetSpline();

private:
  vtkDentalArchSampler(const vtkDentalArchSampler&) = delete;
  void operator=(const vtkDentalArchSampler&) = delete;
};

#endif