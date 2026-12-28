/**
 * @class   vtkDentalCoordinateService
 * @brief   Coordinate conversion and volume geometry helpers for TimStudio Dental 3D.
 *
 * Implements the IJK <-> LPS <-> RAS conversions, spacing, origin and
 * direction handling required by T010 (plan section 3.1).
 *
 * Conventions:
 *  - IJK: integer voxel indices (0-based).
 *  - LPS: DICOM patient coordinate system (mm), X=Left, Y=Posterior, Z=Superior.
 *  - RAS: Slicer/VTK world coordinate system (mm), X=Right, Y=Anterior, Z=Superior.
 *
 * The direction cosine matrix is stored row-major as 9 doubles and maps
 * voxel axes (IJK) to LPS world axes (DICOM ImageOrientationPatient convention).
 */

#ifndef vtkDentalCoordinateService_h
#define vtkDentalCoordinateService_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <ostream>

#include "vtkDentalGeometryExport.h"

class vtkMatrix4x4;

class VTK_DENTALGEOMETRY_EXPORT vtkDentalCoordinateService : public vtkObject
{
public:
  static vtkDentalCoordinateService* New();
  vtkTypeMacro(vtkDentalCoordinateService, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Convert a single voxel index to a physical point in the given output space.
  /// outputSpace: 0 = LPS (patient/DICOM), 1 = RAS (Slicer world).
  /// Returns false if the direction is degenerate (non-finite values).
  bool VoxelToPhysical(const double ijk[3], const double spacing[3], const double origin[3],
    const double directionCosines[9], int outputSpace, double output[3]);

  /// Inverse of VoxelToPhysical: physical point -> integer voxel indices (floor).
  /// outputSpace: 0 = LPS, 1 = RAS.
  bool PhysicalToVoxel(const double xyz[3], const double spacing[3], const double origin[3],
    const double directionCosines[9], int outputSpace, int ijk[3]);

  /// Build a 4x4 homogeneous voxel-to-RAS matrix from the same inputs.
  /// Equivalent to Slicer's volume IJKToRASMatrix.
  bool VoxelToRasMatrix(const double spacing[3], const double origin[3],
    const double directionCosines[9], vtkMatrix4x4* matrix);

  /// Convert direction cosines (IJK->LPS) to direction cosines (IJK->RAS).
  /// RAS = diag(-1,-1,1) * LPS.
  void LpsToRasDirectionCosines(const double lps[9], double ras[9]);

  /// Check that a 3x3 direction cosine matrix is orthonormal within tolerance.
  /// Used by T011 to detect inconsistent slice orientations.
  bool IsOrthonormal(const double directionCosines[9], double tolerance = 1e-4);

  /// Check that two direction cosine matrices are consistent (same slice frame),
  /// e.g. consecutive DICOM slices of one series. tolerance is max abs
  /// component difference.
  bool AreConsistent(const double a[9], const double b[9], double tolerance = 1e-4);

  /// Validate spacing values (all finite and strictly positive).
  bool IsValidSpacing(const double spacing[3]);

protected:
  vtkDentalCoordinateService();
  ~vtkDentalCoordinateService() override = default;

private:
  vtkDentalCoordinateService(const vtkDentalCoordinateService&) = delete;
  void operator=(const vtkDentalCoordinateService&) = delete;
};

#endif