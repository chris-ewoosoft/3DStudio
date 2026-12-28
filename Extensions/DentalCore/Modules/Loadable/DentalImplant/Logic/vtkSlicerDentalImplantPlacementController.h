/**
 * @class   vtkSlicerDentalImplantPlacementController
 * @brief   Implant placement state with a single standard transform reused
 *          across MPR, CPR and 3D views, plus save/load and undo (T024).
 *
 * Design rules:
 *  - One placement per implant: position (RAS mm) + rotation about the
 *    implant axis (deg). The 4x4 matrix is derived through
 *    vtkSlicerDentalImplantModuleLogic::BuildPlacementTransform so MPR,
 *    CPR and 3D views can never disagree about the implant pose.
 *  - Every mutating operation pushes the previous state onto an undo stack;
 *    Undo() restores it. Undo history is bounded.
 *  - Save/Load uses the same atomic write pattern as vtkDentalCaseStore.
 */

#ifndef vtkSlicerDentalImplantPlacementController_h
#define vtkSlicerDentalImplantPlacementController_h

#include "vtkSlicerDentalImplantModuleLogic.h"

#include <vtkIndent.h>
#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkSlicerDentalImplantModuleLogicExport.h"

class VTK_SLICER_DENTALIMPLANT_MODULE_LOGIC_EXPORT vtkSlicerDentalImplantPlacementController : public vtkObject
{
public:
  /// One placed implant instance.
  struct Placement
  {
    std::string ImplantCode;    ///< catalog code (must exist in the catalog)
    double PositionRAS[3];      ///< implant entry position (RAS mm)
    double RotationZDeg;        ///< rotation about the implant axis (deg)
    std::string Label;          ///< display label (tooth number etc.)
  };

  static vtkSlicerDentalImplantPlacementController* New();
  vtkTypeMacro(vtkSlicerDentalImplantPlacementController, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Set the catalog used for validation of new placements.
  void SetCatalog(const std::vector<vtkSlicerDentalImplantModuleLogic::ImplantEntry>& catalog);

  /// Add or update a placement. Returns false when the implant code is not
  /// in the catalog; the previous state is preserved on failure.
  bool SetPlacement(const Placement& placement);

  /// Get the standard 4x4 placement transform for an implant code.
  /// Returns false when the implant is not placed.
  bool GetPlacementTransform(const std::string& implantCode, double matrix[16]) const;

  /// All current placements.
  const std::vector<Placement>& GetPlacements() const { return this->Placements; }

  /// Remove a placement by implant code.
  bool RemovePlacement(const std::string& implantCode);

  /// Undo the last mutation. Returns false when the history is empty.
  bool Undo();

  /// Save placements to a JSON file (atomic: tmp -> verify -> rename).
  bool Save(const std::string& path) const;

  /// Load placements from a JSON file; replaces the current state on success.
  bool Load(const std::string& path);

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkSlicerDentalImplantPlacementController();
  ~vtkSlicerDentalImplantPlacementController() override;

  void PushUndo();

  std::vector<Placement> Placements;
  std::vector<vtkSlicerDentalImplantModuleLogic::ImplantEntry> Catalog;
  std::vector<std::vector<Placement>> UndoStack;
  vtkSlicerDentalImplantModuleLogic* ModuleLogic;
  mutable std::string LastErrorMessage;

private:
  vtkSlicerDentalImplantPlacementController(const vtkSlicerDentalImplantPlacementController&) = delete;
  void operator=(const vtkSlicerDentalImplantPlacementController&) = delete;
};

#endif