/**
 * @class   vtkDentalScanRegistration
 * @brief   Rigid registration of a surface scan against a reference volume
 *          frame: landmark-based alignment followed by ICP refinement
 *          (T029, plan 5.2).
 *
 * Design rules:
 *  - The original transform is ALWAYS kept (GetOriginalTransform) so the
 *    caller can undo the result (AllowUndo requirement).
 *  - Registration error is measured on INDEPENDENT fiducials that were not
 *    used during fitting (AddIndependentFiducial).
 *  - Insufficient overlap between the two point sets is reported as a
 *    failure, never silently accepted (T030 blocking rule).
 */

#ifndef vtkDentalScanRegistration_h
#define vtkDentalScanRegistration_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkDentalRegistrationExport.h"

class VTK_DENTALREGISTRATION_EXPORT vtkDentalScanRegistration : public vtkObject
{
public:
  static vtkDentalScanRegistration* New();
  vtkTypeMacro(vtkDentalScanRegistration, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Moving surface points (scan), world frame (RAS mm).
  void SetMovingPoints(const std::vector<double>& points);

  /// Fixed reference points (segmentation surface), world frame (RAS mm).
  void SetFixedPoints(const std::vector<double>& points);

  /// Paired landmarks used for the initial alignment. Both frames are given
  /// as (moving, fixed) pairs of xyz triples.
  void AddLandmarkPair(const double moving[3], const double fixed[3]);

  /// Fiducials used ONLY for error measurement (must not be part of fitting).
  void AddIndependentFiducial(const double moving[3], const double fixed[3]);

  /// Run landmark alignment + ICP refinement. Returns false on failure
  /// (insufficient overlap, degenerate landmarks) with a message.
  bool Register(double resultingTransform[16]);

  /// Undo: retrieve the transform that was active before Register().
  const double* GetOriginalTransform() const { return this->OriginalTransform; }

  /// RMS error (mm) measured on the independent fiducials after Register().
  double GetIndependentErrorMM() const { return this->IndependentErrorMM; }

  /// Restore the pre-registration transform.
  void Undo();

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkDentalScanRegistration();
  ~vtkDentalScanRegistration() override;

  /// Landmark-based rigid alignment (centroid + Kabsch). Writes a 4x4 matrix.
  bool LandmarkAlign(const std::vector<double>& moving, const std::vector<double>& fixed,
                     const std::vector<double>& movingPairs, const std::vector<double>& fixedPairs,
                     double transform[16]);

  /// One ICP iteration step: nearest-point correspondence + Kabsch update.
  void ICPStep(const std::vector<double>& moving, const std::vector<double>& fixed,
               double transform[16], int iterations);

  std::vector<double> MovingPoints;
  std::vector<double> FixedPoints;
  std::vector<double> LandmarkMoving;
  std::vector<double> LandmarkFixed;
  std::vector<double> IndependentMoving;
  std::vector<double> IndependentFixed;
  double OriginalTransform[16];
  double IndependentErrorMM = -1.0;
  std::string LastErrorMessage;

private:
  vtkDentalScanRegistration(const vtkDentalScanRegistration&) = delete;
  void operator=(const vtkDentalScanRegistration&) = delete;
};

#endif