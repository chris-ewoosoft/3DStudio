/**
 * @class   vtkSlicerDentalPanoramaModuleLogic
 * @brief   Arch position synchronization for the panoramic view (T017, plan 4.1).
 *
 * Keeps the MPR crosshair positions in sync with the arch parameter used by
 * the CPR reconstruction:
 *  - Given an arch sample index, computes the corresponding physical position
 *    and the three orthogonal viewing directions (tangent/normal/binormal).
 *  - Maps a pixel in the panoramic image back to a physical ray (position +
 *    direction) WITHOUT collapsing it to a unique 3D point until a depth is
 *    chosen (plan requirement: "khong bien pixel anh xa slab thanh diem 3D
 *    duy nhat khi chua chon do sau").
 */

#ifndef vtkSlicerDentalPanoramaModuleLogic_h
#define vtkSlicerDentalPanoramaModuleLogic_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>

#include "vtkSlicerDentalPanoramaModuleLogicExport.h"

#include <vtkDentalArchSampler.h>

class VTK_SLICER_DENTALPANORAMA_MODULE_LOGIC_EXPORT vtkSlicerDentalPanoramaModuleLogic : public vtkObject
{
public:
  static vtkSlicerDentalPanoramaModuleLogic* New();
  vtkTypeMacro(vtkSlicerDentalPanoramaModuleLogic, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  vtkSetObjectMacro(ArchSampler, vtkDentalArchSampler);
  vtkGetObjectMacro(ArchSampler, vtkDentalArchSampler);

  /// Current arch sample index (clamped to the sampled range).
  vtkSetMacro(ArchIndex, int);
  vtkGetMacro(ArchIndex, int);

  /// Get the physical position of the current arch sample (mm).
  bool GetArchPosition(double position[3]);

  /// Get the viewing frame at the current arch sample:
  /// tangent = travel direction, normal = slab direction, binormal = height.
  bool GetArchFrame(double tangent[3], double normal[3], double binormal[3]);

  /// Map a panoramic pixel (column j along the arch, row i across the slab)
  /// to a physical ray: origin = arch position + normal * rowOffset,
  /// direction = binormal. Returns false when no depth has been chosen.
  /// depthMm < 0 means "no depth chosen": the method still returns the ray
  /// but sets RayIsComplete to false so callers must not treat the origin as
  /// a unique 3D point.
  bool PixelToRay(int column, int row, double rowSpacingMm,
    double origin[3], double direction[3], bool& rayIsComplete);

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkSlicerDentalPanoramaModuleLogic();
  ~vtkSlicerDentalPanoramaModuleLogic() override;

  vtkDentalArchSampler* ArchSampler;
  int ArchIndex;
  std::string LastErrorMessage;

private:
  vtkSlicerDentalPanoramaModuleLogic(const vtkSlicerDentalPanoramaModuleLogic&) = delete;
  void operator=(const vtkSlicerDentalPanoramaModuleLogic&) = delete;
};

#endif