/**
 * @class   vtkSlicerDentalMeasurementModuleLogic
 * @brief   Physical-space measurements for dental Markups (T020, plan 4.3).
 *
 * Computes length, angle and area from point lists expressed in the Slicer
 * world coordinate system (RAS, mm), so results are independent of the
 * display transform and remain valid after save/reload (the plan requires
 * comparing results before and after saving).
 *
 * All methods validate finiteness and minimum point counts, reporting errors
 * instead of returning garbage.
 */

#ifndef vtkSlicerDentalMeasurementModuleLogic_h
#define vtkSlicerDentalMeasurementModuleLogic_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkSlicerDentalMeasurementModuleLogicExport.h"

class VTK_SLICER_DENTALMEASUREMENT_MODULE_LOGIC_EXPORT vtkSlicerDentalMeasurementModuleLogic : public vtkObject
{
public:
  static vtkSlicerDentalMeasurementModuleLogic* New();
  vtkTypeMacro(vtkSlicerDentalMeasurementModuleLogic, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Total polyline length in mm through the given RAS points.
  /// points: xyz triplets. Returns -1.0 on invalid input.
  double PolylineLengthMM(const std::vector<double>& pointsRAS) const;

  /// Angle at vertex b between rays b->a and b->c, in degrees [0, 180].
  /// Returns -1.0 on invalid/degenerate input.
  double AngleAtVertexDeg(const double a[3], const double b[3], const double c[3]) const;

  /// Area of the polygon defined by coplanar RAS points via the Newell method
  /// (robust for near-planar and slightly non-planar polygons), in mm^2.
  /// Returns -1.0 on invalid input.
  double PolygonAreaMM2(const std::vector<double>& pointsRAS) const;

  /// Distance from point p to the segment a-b, in mm. Returns -1.0 on invalid input.
  double PointToSegmentDistanceMM(const double p[3], const double a[3], const double b[3]) const;

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkSlicerDentalMeasurementModuleLogic();
  ~vtkSlicerDentalMeasurementModuleLogic() override;

  mutable std::string LastErrorMessage;

private:
  vtkSlicerDentalMeasurementModuleLogic(const vtkSlicerDentalMeasurementModuleLogic&) = delete;
  void operator=(const vtkSlicerDentalMeasurementModuleLogic&) = delete;
};

#endif