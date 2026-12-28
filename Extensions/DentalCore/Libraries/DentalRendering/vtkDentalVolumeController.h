/**
 * @class   vtkDentalVolumeController
 * @brief   Volume rendering configuration for TimStudio Dental 3D (T013).
 *
 * Skeleton implementation. Encapsulates the volume rendering settings the
 * app applies on top of Slicer's VolumeRendering module: bone/tooth presets,
 * ROI (crop) box, clipping planes and interactive-vs-static quality modes,
 * with VRAM budget reporting.
 *
 * At integration time the setters map onto vtkMRMLVolumeRenderingDisplayNode /
 * vtkMRMLVolumeProperty nodes; this class keeps the policy (which presets,
 * what quality trade-offs) independent of Slicer widget plumbing.
 */

#ifndef vtkDentalVolumeController_h
#define vtkDentalVolumeController_h

#include <vtkObject.h>

#include <array>
#include <string>
#include <vector>

#include "vtkDentalRenderingExport.h"

class VTK_DENTALRENDERING_EXPORT vtkDentalVolumeController : public vtkObject
{
public:
  static vtkDentalVolumeController* New();
  vtkTypeMacro(vtkDentalVolumeController, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Rendering quality presets.
  enum QualityMode { Interactive = 0, Static = 1 };

  /// Named transfer-function presets.
  enum Preset { Bone = 0, Tooth = 1, Custom = 2 };

  /// Apply a named preset. Returns false for unknown preset names.
  bool ApplyPreset(const std::string& presetName);

  /// Get the currently applied preset name.
  std::string GetPresetName() const;

  /// Set the ROI (axis-aligned crop box) in RAS world coordinates (mm).
  /// Bounds are [xmin xmax ymin ymax zmin zmax]; must be finite and non-degenerate.
  bool SetRoiBounds(const double bounds[6]);

  /// Get the ROI bounds. Returns false if no ROI is set.
  bool GetRoiBounds(double bounds[6]) const;

  /// Clear the ROI (render full volume).
  void ClearRoi();

  /// Add a clipping plane defined by origin (RAS mm) and normal (unit vector).
  /// Returns false if invalid; returns the plane index on success (-1 on failure).
  int AddClippingPlane(const double origin[3], const double normal[3]);

  /// Remove all clipping planes.
  void ClearClippingPlanes();

  /// Number of active clipping planes.
  int GetClippingPlaneCount() const;

  /// Set the quality mode. Interactive favors frame rate (lower resolution
  /// sampling); Static favors image quality (full sampling).
  void SetQualityMode(QualityMode mode);

  /// Get the current quality mode.
  QualityMode GetQualityMode() const;

  /// Estimated VRAM (MiB) needed to hold the volume at the given dimensions
  /// and voxel size (bytes per voxel). Used to warn before allocation.
  double EstimateVolumeVramMib(int dimensions[3], double bytesPerVoxel) const;

  /// Check whether the estimated VRAM fits within the reported GPU budget
  /// (MiB). Returns false when the volume does not fit (caller must warn).
  bool FitsInVramBudget(int dimensions[3], double bytesPerVoxel, double budgetMib) const;

protected:
  vtkDentalVolumeController();
  ~vtkDentalVolumeController() override = default;

private:
  std::string PresetName;
  bool RoiSet;
  double RoiBounds[6];
  std::vector<std::array<double, 6>> ClippingPlanes; // origin(3) + normal(3)
  QualityMode Mode;

  vtkDentalVolumeController(const vtkDentalVolumeController&) = delete;
  void operator=(const vtkDentalVolumeController&) = delete;
};

#endif