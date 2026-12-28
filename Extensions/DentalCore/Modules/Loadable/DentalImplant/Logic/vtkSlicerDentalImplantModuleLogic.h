/**
 * @class   vtkSlicerDentalImplantModuleLogic
 * @brief   Implant catalog validation and placement transform helpers (T023, plan 5.1).
 *
 * Skeleton scope for Phase 4 parallel work:
 *  - Implant catalog entries carry code, dimensions (diameter/length), axis
 *    direction, units and mesh version; entries are validated on load.
 *  - Placement is expressed as ONE standard transform (4x4 RAS) that is
 *    reused consistently across MPR, CPR and 3D views (T024 requirement).
 *
 * Full catalog loading from authorized sources and undo/redo integration are
 * deferred to Phase 5 implementation tasks; this logic provides the data
 * model and validation used by those tasks.
 */

#ifndef vtkSlicerDentalImplantModuleLogic_h
#define vtkSlicerDentalImplantModuleLogic_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkSlicerDentalImplantModuleLogicExport.h"

class VTK_SLICER_DENTALIMPLANT_MODULE_LOGIC_EXPORT vtkSlicerDentalImplantModuleLogic : public vtkObject
{
public:
  /// One catalog entry.
  struct ImplantEntry
  {
    std::string Code;          ///< manufacturer catalog code
    double DiameterMM;         ///< outer diameter (mm)
    double LengthMM;          ///< implant body length (mm)
    double AxisX, AxisY, AxisZ; ///< implant axis direction (unit, patient frame)
    std::string Units;        ///< expected "mm"
    int MeshVersion;          ///< version of the associated mesh asset
  };

  static vtkSlicerDentalImplantModuleLogic* New();
  vtkTypeMacro(vtkSlicerDentalImplantModuleLogic, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Validate one catalog entry. Returns false with an explanatory message
  /// when the code is empty, dimensions are non-positive, the axis is not a
  /// unit vector, units are wrong or the mesh version is negative.
  bool ValidateEntry(const ImplantEntry& entry) const;

  /// Validate a whole catalog; stops at the first invalid entry.
  bool ValidateCatalog(const std::vector<ImplantEntry>& catalog) const;

  /// Build the standard placement transform from a position (RAS mm) and a
  /// rotation about the Z axis (deg). The implant axis is assumed +Z in the
  /// implant local frame; the result maps implant-local to RAS world.
  void BuildPlacementTransform(const double positionRAS[3], double rotationZDeg, double matrix[16]);

  /// Apply an inverse of the placement transform to a world point.
  void WorldToImplantLocal(const double worldRAS[3], const double placement[16], double local[3]);

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkSlicerDentalImplantModuleLogic();
  ~vtkSlicerDentalImplantModuleLogic() override;

  mutable std::string LastErrorMessage;

private:
  vtkSlicerDentalImplantModuleLogic(const vtkSlicerDentalImplantModuleLogic&) = delete;
  void operator=(const vtkSlicerDentalImplantModuleLogic&) = delete;
};

#endif