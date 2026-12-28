/**
 * @class   vtkSlicerDentalSegmentationModuleLogic
 * @brief   Segmentation helpers for the dental workflow (T027, plan 5.2).
 *
 * Skeleton scope for Phase 5:
 *  - Threshold segmentation over a scalar volume with clamped window.
 *  - Region edit (add/remove label in a sphere) operating on a label map.
 *  - Surface extraction wrapper delegating to vtkMarchingCubes and a
 *    geometry-preserving mask save/load contract (label -> world mapping
 *    through the volume's IJKToRAS matrix).
 *
 * Full GUI (freehand drawing, surface model interaction) is wired by the
 * module's Qt layer on top of this logic.
 */

#ifndef vtkSlicerDentalSegmentationModuleLogic_h
#define vtkSlicerDentalSegmentationModuleLogic_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkSlicerDentalSegmentationModuleLogicExport.h"

class VTK_SLICER_DENTALSEGMENTATION_MODULE_LOGIC_EXPORT vtkSlicerDentalSegmentationModuleLogic : public vtkObject
{
public:
  static vtkSlicerDentalSegmentationModuleLogic* New();
  vtkTypeMacro(vtkSlicerDentalSegmentationModuleLogic, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Threshold a scalar volume (raw values) into a label map.
  /// lower/upper are in volume intensity units; the output label map uses
  /// the same IJK grid. Returns false when inputs are inconsistent.
  bool ThresholdSegment(const std::vector<double>& volume, const int dims[3],
                        double lower, double upper, std::vector<unsigned char>& labelMap);

  /// Paint or erase a label inside a sphere of given radius (voxels) at the
  /// given IJK center of a label map.
  void EditRegionSphere(std::vector<unsigned char>& labelMap, const int dims[3],
                        const int centerIJK[3], int radiusVoxels, unsigned char label, bool erase);

  /// Extract an isosurface (marching cubes) of a label map for a given label.
  /// Returns the surface points (world RAS mm, computed from dims, spacing
  /// and origin) and triangle connectivity.
  bool ExtractSurface(const std::vector<unsigned char>& labelMap, const int dims[3],
                      const double spacing[3], const double originRAS[3],
                      unsigned char label,
                      std::vector<double>& pointsWorld, std::vector<int>& triangles);

  /// Save a label map to a .seg.nii.gz-style binary file with a header that
  /// records dims, spacing, origin and the IJKToRAS matrix (geometry preserved).
  bool SaveMask(const std::vector<unsigned char>& labelMap, const int dims[3],
                const double spacing[3], const double originRAS[3],
                const double ijkToRAS[16], const std::string& path) const;

  /// Load a mask written by SaveMask; rejects files whose recorded geometry
  /// does not match the supplied volume geometry (mismatch => false).
  bool LoadMask(const std::string& path, std::vector<unsigned char>& labelMap,
                int dims[3], double spacing[3], double originRAS[3], double ijkToRAS[16]) const;

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkSlicerDentalSegmentationModuleLogic();
  ~vtkSlicerDentalSegmentationModuleLogic() override;

  mutable std::string LastErrorMessage;

private:
  vtkSlicerDentalSegmentationModuleLogic(const vtkSlicerDentalSegmentationModuleLogic&) = delete;
  void operator=(const vtkSlicerDentalSegmentationModuleLogic&) = delete;
};

#endif