/**
 * @class   vtkSlicerDentalNerveModuleLogic
 * @brief   Nerve pathway drawing, radius and multiplanar display data
 *          (T021, plan 4.3).
 *
 * Skeleton scope for Phase 5:
 *  - A nerve pathway is a polyline in RAS mm with a per-point radius
 *    (mm). The pathway is stored once and projected to MPR/CPR/3D views
 *    by the module GUI; this logic owns the geometry and validation.
 *  - Editing (adding/moving points) is supported; the pathway is validated
 *    on every mutation (finite values, positive radii, minimum point count).
 *  - Save/load uses the same atomic pattern as the case store so the
 *    pathway survives save -> reopen round trips.
 */

#ifndef vtkSlicerDentalNerveModuleLogic_h
#define vtkSlicerDentalNerveModuleLogic_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkSlicerDentalNerveModuleLogicExport.h"

class VTK_SLICER_DENTALNERVE_MODULE_LOGIC_EXPORT vtkSlicerDentalNerveModuleLogic : public vtkObject
{
public:
  /// One point of the nerve pathway.
  struct PathPoint
  {
    double PositionRAS[3]; ///< world position (RAS mm)
    double RadiusMM;      ///< local nerve radius (mm)
  };

  static vtkSlicerDentalNerveModuleLogic* New();
  vtkTypeMacro(vtkSlicerDentalNerveModuleLogic, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Start a new pathway (clears any existing one).
  void BeginPathway();

  /// Append a point; returns false when the point is invalid.
  bool AppendPoint(const PathPoint& point);

  /// Move an existing point; index out of range or invalid point => false.
  bool UpdatePoint(size_t index, const PathPoint& point);

  /// Remove a point by index.
  bool RemovePoint(size_t index);

  /// Current pathway.
  const std::vector<PathPoint>& GetPathway() const { return this->Pathway; }

  /// Total pathway length (mm), sum of segment lengths.
  double GetPathwayLengthMM() const;

  /// Project the pathway onto an axial/coronal/sagittal slice plane through
  /// `planePointRAS` with the given normal (unit). Returns 2D coordinates
  /// (u, v) in the plane basis; points farther than toleranceMM from the
  /// plane are skipped.
  void ProjectToPlane(const double planePointRAS[3], const double normal[3],
                      double toleranceMM, std::vector<std::pair<double, double>>& uv) const;

  /// Save the pathway to JSON (atomic write).
  bool Save(const std::string& path) const;

  /// Load a pathway from JSON; replaces current state on success.
  bool Load(const std::string& path);

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkSlicerDentalNerveModuleLogic();
  ~vtkSlicerDentalNerveModuleLogic() override;

  std::vector<PathPoint> Pathway;
  mutable std::string LastErrorMessage;

private:
  vtkSlicerDentalNerveModuleLogic(const vtkSlicerDentalNerveModuleLogic&) = delete;
  void operator=(const vtkSlicerDentalNerveModuleLogic&) = delete;
};

#endif