#include "vtkSlicerDentalImplantPlanningReport.h"

#include <vtkObjectFactory.h>

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

vtkStandardNewMacro(vtkSlicerDentalImplantPlanningReport);

//----------------------------------------------------------------------------
vtkSlicerDentalImplantPlanningReport::vtkSlicerDentalImplantPlanningReport() = default;

//----------------------------------------------------------------------------
vtkSlicerDentalImplantPlanningReport::~vtkSlicerDentalImplantPlanningReport() = default;

//----------------------------------------------------------------------------
void vtkSlicerDentalImplantPlanningReport::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "Placements: " << this->Placements.size() << "\n";
  os << indent << "ClearanceEntries: " << this->Clearance.size() << "\n";
}

//----------------------------------------------------------------------------
void vtkSlicerDentalImplantPlanningReport::SetPlacements(
  const std::vector<vtkSlicerDentalImplantPlacementController::Placement>& placements)
{
  this->Placements = placements;
}

//----------------------------------------------------------------------------
void vtkSlicerDentalImplantPlanningReport::SetClearanceResults(const std::vector<ImplantReportEntry>& entries)
{
  this->Clearance = entries;
}

//----------------------------------------------------------------------------
std::string vtkSlicerDentalImplantPlanningReport::Render() const
{
  std::ostringstream out;
  out << "TimStudio Dental 3D - Implant Planning Report (internal)\n";
  out << "======================================================="
         "====================================================\n\n";
  out << "Units: millimetres (mm). Coordinate frame: RAS.\n";
  out << "NOTE: This report is for planning support only. It is not a\n";
  out << "clinical conclusion. Items marked NOT EVALUATED must be reviewed.\n\n";

  for (const auto& p : this->Placements)
  {
    out << "Implant: " << p.ImplantCode;
    if (!p.Label.empty())
    {
      out << " (" << p.Label << ")";
    }
    out << "\n";
    out << "  Position (RAS mm): (" << std::fixed << std::setprecision(2)
        << p.PositionRAS[0] << ", " << p.PositionRAS[1] << ", " << p.PositionRAS[2] << ")\n";
    out << "  Rotation about axis: " << p.RotationZDeg << " deg\n";

    const auto it = std::find_if(this->Clearance.begin(), this->Clearance.end(),
      [&](const ImplantReportEntry& e) { return e.ImplantCode == p.ImplantCode; });
    if (it == this->Clearance.end())
    {
      out << "  Bone clearance: NOT EVALUATED -- review required.\n";
      out << "  Nerve relation: NOT EVALUATED -- review required.\n\n";
      continue;
    }

    if (it->BoneEvaluated)
    {
      out << "  Bone clearance: " << std::fixed << std::setprecision(2) << it->ClearanceMM << " mm";
      out << (it->Intersects ? " -- INTERSECTION DETECTED\n" : "\n");
    }
    else
    {
      out << "  Bone clearance: NOT EVALUATED (no bone surface supplied)\n";
    }

    out << "  Nerve relation: "
        << (it->NerveEvaluated ? "evaluated -- see notes\n"
                               : "NOT EVALUATED (no nerve surface supplied) -- review required\n");

    if (!it->Notes.empty())
    {
      out << "  Notes: " << it->Notes << "\n";
    }
    out << "\n";
  }

  out << "End of report.\n";
  return out.str();
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalImplantPlanningReport::WriteToFile(const std::string& path) const
{
  std::ofstream f(path, std::ios::binary | std::ios::trunc);
  if (!f)
  {
    this->LastErrorMessage = "Cannot open report file: " + path;
    return false;
  }
  f << this->Render();
  if (!f)
  {
    this->LastErrorMessage = "Write failed: " + path;
    return false;
  }
  return true;
}