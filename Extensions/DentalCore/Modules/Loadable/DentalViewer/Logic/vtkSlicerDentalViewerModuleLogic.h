/**
 * @class   vtkSlicerDentalViewerModuleLogic
 * @brief   MPR view coordination logic for the TimStudio Dental Viewer module (T012).
 *
 * Skeleton implementation. Owns the coordination contract between the three
 * orthogonal views (axial/coronal/sagittal): shared crosshair position,
 * slice offsets, window/level, zoom and slab (oblique) parameters.
 *
 * The Qt widget layer (Slice Logic observers, crosshair, W/L, zoom) binds to
 * this class; the actual MRML nodes are accessed through the standard
 * Slicer ViewControllers / Volumes APIs at integration time.
 */

#ifndef vtkSlicerDentalViewerModuleLogic_h
#define vtkSlicerDentalViewerModuleLogic_h

#include <vtkObject.h>

#include <string>

#include "vtkSlicerDentalViewerModuleLogicExport.h"

class VTK_SLICER_DENTALVIEWER_MODULE_LOGIC_EXPORT vtkSlicerDentalViewerModuleLogic : public vtkObject
{
public:
  static vtkSlicerDentalViewerModuleLogic* New();
  vtkTypeMacro(vtkSlicerDentalViewerModuleLogic, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Orthogonal slice identifiers used throughout the viewer.
  enum SliceAxis { Axial = 0, Coronal = 1, Sagittal = 2 };

  /// Set the shared crosshair position in RAS world coordinates (mm).
  /// All views must show this position; returns false if input is invalid.
  virtual bool SetCrosshairPosition(double x, double y, double z);

  /// Get the shared crosshair position (RAS, mm).
  void GetCrosshairPosition(double position[3]);

  /// Set the slice offset (index along the slice normal) for one axis.
  virtual bool SetSliceOffset(SliceAxis axis, int offset);

  /// Get the slice offset for one axis. Returns -1 for invalid axis.
  int GetSliceOffset(SliceAxis axis);

  /// Set window/level (in HU or display units) applied to all views.
  virtual bool SetWindowLevel(double window, double level);

  /// Get the current window/level.
  void GetWindowLevel(double& window, double& level);

  /// Set the slab (oblique slice) parameters: enabled flag plus normal
  /// direction (unit vector, RAS) and center point (RAS, mm).
  virtual bool SetSlab(bool enabled, const double normal[3], const double center[3]);

  /// Query slab state.
  bool GetSlabState(bool& enabled, double normal[3], double center[3]);

  /// Set relative zoom factor (1.0 = fit). Shared across views so the
  /// same anatomical scale is shown everywhere.
  virtual bool SetZoom(double factor);

  /// Validate a slice offset against volume extents; used after reorientation
  /// to confirm the same anatomic point is displayed in all three views.
  bool IsOffsetInRange(SliceAxis axis, int offset, int extent) const;

protected:
  vtkSlicerDentalViewerModuleLogic();
  ~vtkSlicerDentalViewerModuleLogic() override = default;

private:
  double CrosshairPosition[3] = {0.0, 0.0, 0.0};
  int SliceOffsets[3] = {0, 0, 0};
  double Window = 1500.0; // dental bone preset default
  double Level = 300.0;
  bool SlabEnabled = false;
  double SlabNormal[3] = {0.0, 0.0, 1.0};
  double SlabCenter[3] = {0.0, 0.0, 0.0};
  double ZoomFactor = 1.0;

  vtkSlicerDentalViewerModuleLogic(const vtkSlicerDentalViewerModuleLogic&) = delete;
  void operator=(const vtkSlicerDentalViewerModuleLogic&) = delete;
};

#endif