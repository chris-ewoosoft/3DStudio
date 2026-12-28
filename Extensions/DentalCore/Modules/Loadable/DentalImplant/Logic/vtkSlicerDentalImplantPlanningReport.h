/**
 * @class   vtkSlicerDentalImplantPlanningReport
 * @brief   Internal planning report generation (T026, plan 5.1).
 *
 * Produces a plain-text report containing, per placed implant: catalog
 * code, dimensions, units, clearance results and explicit warnings for
 * anything that has NOT been evaluated (e.g. nerve relation when no nerve
 * surface was supplied). The report never states "safe" for unevaluated
 * items.
 */

#ifndef vtkSlicerDentalImplantPlanningReport_h
#define vtkSlicerDentalImplantPlanningReport_h

#include "vtkSlicerDentalImplantModuleLogic.h"
#include "vtkSlicerDentalImplantPlacementController.h"

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkSlicerDentalImplantModuleLogicExport.h"

class vtkDentalClearance;

class VTK_SLICER_DENTALIMPLANT_MODULE_LOGIC_EXPORT vtkSlicerDentalImplantPlanningReport : public vtkObject
{
public:
  /// Clearance summary for one implant, filled by the caller (module GUI).
  struct ImplantReportEntry
  {
    std::string ImplantCode;
    std::string Label;
    double ClearanceMM;              ///< min clearance to bone (mm), -1 when not evaluated
    bool BoneEvaluated;               ///< was a bone surface supplied?
    bool NerveEvaluated;              ///< was a nerve surface supplied?
    bool Intersects;                 ///< intersection detected with bone
    std::string Notes;               ///< free-form notes
  };

  static vtkSlicerDentalImplantPlanningReport* New();
  vtkTypeMacro(vtkSlicerDentalImplantPlanningReport, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Set the placements to include in the report.
  void SetPlacements(const std::vector<vtkSlicerDentalImplantPlacementController::Placement>& placements);

  /// Set the clearance summaries.
  void SetClearanceResults(const std::vector<ImplantReportEntry>& entries);

  /// Render the report to a string (UTF-8, plain text).
  std::string Render() const;

  /// Write the report to a file; returns false on IO failure.
  bool WriteToFile(const std::string& path) const;

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkSlicerDentalImplantPlanningReport();
  ~vtkSlicerDentalImplantPlanningReport() override;

  std::vector<vtkSlicerDentalImplantPlacementController::Placement> Placements;
  std::vector<ImplantReportEntry> Clearance;
  mutable std::string LastErrorMessage;

private:
  vtkSlicerDentalImplantPlanningReport(const vtkSlicerDentalImplantPlanningReport&) = delete;
  void operator=(const vtkSlicerDentalImplantPlanningReport&) = delete;
};

#endif