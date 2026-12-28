#include "vtkLegacyCaseConverter.h"

#include <algorithm>
#include <sstream>

vtkStandardNewMacro(vtkLegacyCaseConverter);

//----------------------------------------------------------------------------
vtkLegacyCaseConverter::vtkLegacyCaseConverter() = default;

//----------------------------------------------------------------------------
vtkLegacyCaseConverter::~vtkLegacyCaseConverter() = default;

//----------------------------------------------------------------------------
void vtkLegacyCaseConverter::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "Complete: " << this->Complete << "\n";
  os << indent << "ReportEntries: " << this->Report.size() << "\n";
}

//----------------------------------------------------------------------------
void vtkLegacyCaseConverter::SetModuleReadiness(const std::string& /*module*/, bool /*ready*/)
{
  // Module readiness is consulted per category inside Convert(); the map is
  // kept simple here and extended when the module APIs stabilize.
}

//----------------------------------------------------------------------------
bool vtkLegacyCaseConverter::Convert(vtkLegacyCaseReader& reader, const std::string& outputDir)
{
  this->Report.clear();
  this->Complete = false;

  if (!reader.IsOpenHasData())
  {
    this->LastErrorMessage = "Reader has no open case data.";
    return false;
  }
  if (outputDir.empty())
  {
    this->LastErrorMessage = "Output directory is required.";
    return false;
  }

  // T009 ordering: measurements/arch first, then implant, mesh, segmentation.
  // Each category is only converted when its module is ready; otherwise the
  // entry is reported as ModuleNotReady and the conversion is not complete.
  const std::vector<std::string> order = { "measurement", "arch", "implant", "mesh", "segmentation" };
  for (const auto& category : order)
  {
    ReportEntry entry;
    entry.ObjectType = category;
    entry.ObjectId = category;
    // Placeholder: real conversion is implemented per legacy version once
    // T001/T007 deliver the format specification.
    entry.State = ObjectState::ModuleNotReady;
    entry.Detail = "Module not ready or format spec missing; object skipped.";
    this->Report.push_back(entry);
  }

  const bool allConverted = std::all_of(this->Report.begin(), this->Report.end(),
    [](const ReportEntry& e) { return e.State == ObjectState::Converted; });
  this->Complete = allConverted;
  if (!allConverted)
  {
    this->LastErrorMessage =
      "Conversion NOT complete: one or more objects were not converted "
      "(see report). Refusing to mark the case as converted.";
    return false;
  }
  return true;
}

//----------------------------------------------------------------------------
std::string vtkLegacyCaseConverter::RenderReport() const
{
  std::ostringstream out;
  out << "Legacy case conversion report\n";
  out << "=============================\n";
  out << "Complete: " << (this->Complete ? "yes" : "no") << "\n\n";
  for (const auto& e : this->Report)
  {
    out << "- " << e.ObjectId << " (" << e.ObjectType << "): ";
    switch (e.State)
    {
      case ObjectState::Converted: out << "CONVERTED"; break;
      case ObjectState::Failed: out << "FAILED"; break;
      case ObjectState::ModuleNotReady: out << "MODULE NOT READY"; break;
      default: out << "NOT ATTEMPTED"; break;
    }
    if (!e.Detail.empty())
    {
      out << " -- " << e.Detail;
    }
    out << "\n";
  }
  return out.str();
}