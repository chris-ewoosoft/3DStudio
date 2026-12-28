/**
 * @class   vtkDentalClearance
 * @brief   Implant clearance / intersection analysis against bone and nerve
 *          surfaces (T025, plan 5.1).
 *
 * Design rules:
 *  - All distances are in millimetres in a common physical frame (RAS).
 *  - The class NEVER concludes "safe" on incomplete data: every query
 *    returns a vtkDentalClearance::Status and the caller must check it.
 *  - Bone and nerve surfaces are supplied as point clouds with optional
 *    triangle connectivity; without connectivity only point-to-surface
 *    (point-to-point cloud) distances are computed and the status is
 *    vtkDentalClearance::InsufficientData.
 */

#ifndef vtkDentalClearance_h
#define vtkDentalClearance_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkDentalGeometryExport.h"

class VTK_DENTALGEOMETRY_EXPORT vtkDentalClearance : public vtkObject
{
public:
  /// Result quality of a clearance query.
  enum Status
  {
    Ok = 0,              ///< full evaluation performed
    InsufficientData,     ///< required surface/connectivity missing
    InvalidInput          ///< empty input or non-finite values
  };

  /// Outcome of one clearance evaluation.
  struct Result
  {
    Status Status = InsufficientData;
    double MinClearanceMM;          ///< smallest distance implant surface <-> reference surface (mm)
    bool Intersects;                ///< true when triangle intersection was detected (only meaningful when Status == Ok)
    std::string Message;            ///< human-readable explanation, incl. why data is insufficient
  };

  static vtkDentalClearance* New();
  vtkTypeMacro(vtkDentalClearance, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Set the implant surface as points (RAS mm) in the implant local frame
  /// plus the 4x4 placement transform (implant-local -> world).
  void SetImplantSurface(const std::vector<double>& pointsLocal, const double placement[16]);

  /// Set a reference anatomical surface (bone or nerve) as world-space points
  /// (RAS mm). Triangles are optional; when absent, triangle-intersection
  /// checks are skipped and results are marked InsufficientData.
  void SetReferenceSurface(const std::vector<double>& worldPoints,
                            const std::vector<int>& triangleIndices);

  /// Evaluate clearance of the implant against the currently set reference
  /// surface. Never throws; failures are reported through Result::Status.
  Result EvaluateClearance() const;

  /// Static helper: minimum distance from a point to a segment (mm).
  static double PointToSegmentDistanceMM(const double point[3],
                                         const double a[3], const double b[3]);

  /// Static helper: minimum distance between two point sets (mm).
  static double MinPointSetDistanceMM(const std::vector<double>& a,
                                      const std::vector<double>& b);

  /// Static helper: detect any segment-segment intersection in 3D.
  /// Returns true when the two segments cross or touch within tolerance.
  static bool SegmentsIntersect(const double a0[3], const double a1[3],
                                const double b0[3], const double b1[3],
                                double toleranceMM);

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkDentalClearance();
  ~vtkDentalClearance() override;

  std::vector<double> ImplantPointsLocal;
  double Placement[16];
  std::vector<double> ReferencePointsWorld;
  std::vector<int> ReferenceTriangles;
  mutable std::string LastErrorMessage;

private:
  vtkDentalClearance(const vtkDentalClearance&) = delete;
  void operator=(const vtkDentalClearance&) = delete;
};

#endif