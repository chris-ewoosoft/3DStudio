#include "vtkSlicerDentalImplantPlacementController.h"

#include <vtkNew.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

vtkStandardNewMacro(vtkSlicerDentalImplantPlacementController);

//----------------------------------------------------------------------------
namespace
{
const size_t MaxUndoDepth = 32;

std::string JsonEscape(const std::string& s)
{
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s)
  {
    switch (c)
    {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default: out += c; break;
    }
  }
  return out;
}

// Minimal JSON string field extraction (flat objects only).
bool ExtractStringField(const std::string& json, const std::string& key, std::string& value)
{
  const std::string pat = "\"" + key + "\"";
  size_t pos = json.find(pat);
  if (pos == std::string::npos)
  {
    return false;
  }
  pos = json.find(':', pos);
  if (pos == std::string::npos)
  {
    return false;
  }
  pos = json.find('"', pos);
  if (pos == std::string::npos)
  {
    return false;
  }
  const size_t end = json.find('"', pos + 1);
  if (end == std::string::npos)
  {
    return false;
  }
  value = json.substr(pos + 1, end - pos - 1);
  return true;
}

bool ExtractNumberField(const std::string& json, const std::string& key, double& value)
{
  const std::string pat = "\"" + key + "\"";
  size_t pos = json.find(pat);
  if (pos == std::string::npos)
  {
    return false;
  }
  pos = json.find(':', pos);
  if (pos == std::string::npos)
  {
    return false;
  }
  try
  {
    value = std::stod(json.substr(pos + 1));
  }
  catch (const std::exception&)
  {
    return false;
  }
  return true;
}
}

//----------------------------------------------------------------------------
vtkSlicerDentalImplantPlacementController::vtkSlicerDentalImplantPlacementController()
{
  this->ModuleLogic = vtkSlicerDentalImplantModuleLogic::New();
}

//----------------------------------------------------------------------------
vtkSlicerDentalImplantPlacementController::~vtkSlicerDentalImplantPlacementController()
{
  if (this->ModuleLogic)
  {
    this->ModuleLogic->Delete();
    this->ModuleLogic = nullptr;
  }
}

//----------------------------------------------------------------------------
void vtkSlicerDentalImplantPlacementController::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "Placements: " << this->Placements.size() << "\n";
  os << indent << "CatalogEntries: " << this->Catalog.size() << "\n";
  os << indent << "UndoDepth: " << this->UndoStack.size() << "\n";
}

//----------------------------------------------------------------------------
void vtkSlicerDentalImplantPlacementController::SetCatalog(
  const std::vector<vtkSlicerDentalImplantModuleLogic::ImplantEntry>& catalog)
{
  this->Catalog = catalog;
}

//----------------------------------------------------------------------------
void vtkSlicerDentalImplantPlacementController::PushUndo()
{
  this->UndoStack.push_back(this->Placements);
  if (this->UndoStack.size() > MaxUndoDepth)
  {
    this->UndoStack.erase(this->UndoStack.begin());
  }
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalImplantPlacementController::SetPlacement(const Placement& placement)
{
  // Validate against the catalog first; never mutate state on failure.
  bool found = false;
  for (const auto& entry : this->Catalog)
  {
    if (entry.Code == placement.ImplantCode)
    {
      found = true;
      break;
    }
  }
  if (!found)
  {
    this->LastErrorMessage = "Implant code not in catalog: " + placement.ImplantCode;
    return false;
  }
  for (int i = 0; i < 3; ++i)
  {
    if (!std::isfinite(placement.PositionRAS[i]))
    {
      this->LastErrorMessage = "Placement position contains non-finite values.";
      return false;
    }
  }
  if (!std::isfinite(placement.RotationZDeg))
  {
    this->LastErrorMessage = "Placement rotation is not finite.";
    return false;
  }

  this->PushUndo();

  auto it = std::find_if(this->Placements.begin(), this->Placements.end(),
    [&](const Placement& p) { return p.ImplantCode == placement.ImplantCode; });
  if (it != this->Placements.end())
  {
    *it = placement;
  }
  else
  {
    this->Placements.push_back(placement);
  }
  return true;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalImplantPlacementController::GetPlacementTransform(
  const std::string& implantCode, double matrix[16]) const
{
  for (const auto& p : this->Placements)
  {
    if (p.ImplantCode == implantCode)
    {
      this->ModuleLogic->BuildPlacementTransform(p.PositionRAS, p.RotationZDeg, matrix);
      return true;
    }
  }
  this->LastErrorMessage = "Implant is not placed: " + implantCode;
  return false;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalImplantPlacementController::RemovePlacement(const std::string& implantCode)
{
  auto it = std::find_if(this->Placements.begin(), this->Placements.end(),
    [&](const Placement& p) { return p.ImplantCode == implantCode; });
  if (it == this->Placements.end())
  {
    this->LastErrorMessage = "Implant is not placed: " + implantCode;
    return false;
  }
  this->PushUndo();
  this->Placements.erase(it);
  return true;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalImplantPlacementController::Undo()
{
  if (this->UndoStack.empty())
  {
    this->LastErrorMessage = "Nothing to undo.";
    return false;
  }
  this->Placements = this->UndoStack.back();
  this->UndoStack.pop_back();
  return true;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalImplantPlacementController::Save(const std::string& path) const
{
  std::ostringstream json;
  json << "{\n";
  json << "  \"format\": \"TimStudioDentalImplantPlacements\",\n";
  json << "  \"version\": 1,\n";
  json << "  \"placements\": [\n";
  for (size_t i = 0; i < this->Placements.size(); ++i)
  {
    const Placement& p = this->Placements[i];
    json << "    { \"code\": \"" << JsonEscape(p.ImplantCode) << "\","
         << " \"label\": \"" << JsonEscape(p.Label) << "\","
         << " \"positionX\": " << p.PositionRAS[0] << ","
         << " \"positionY\": " << p.PositionRAS[1] << ","
         << " \"positionZ\": " << p.PositionRAS[2] << ","
         << " \"rotationZDeg\": " << p.RotationZDeg << " }";
    if (i + 1 < this->Placements.size())
    {
      json << ",";
    }
    json << "\n";
  }
  json << "  ]\n}\n";

  // Atomic write: tmp -> verify -> rename (same pattern as vtkDentalCaseStore).
  const std::string tmp = path + ".tmp";
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out)
    {
      this->LastErrorMessage = "Cannot open temporary file: " + tmp;
      return false;
    }
    out << json.str();
    out.flush();
    if (!out)
    {
      this->LastErrorMessage = "Write failed: " + tmp;
      std::remove(tmp.c_str());
      return false;
    }
  }
  // Verify by reading back.
  {
    std::ifstream in(tmp, std::ios::binary);
    std::ostringstream back;
    back << in.rdbuf();
    if (back.str() != json.str())
    {
      this->LastErrorMessage = "Verification failed for: " + tmp;
      std::remove(tmp.c_str());
      return false;
    }
  }
  std::remove(path.c_str());
  if (std::rename(tmp.c_str(), path.c_str()) != 0)
  {
    this->LastErrorMessage = "Rename failed: " + tmp + " -> " + path;
    std::remove(tmp.c_str());
    return false;
  }
  return true;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalImplantPlacementController::Load(const std::string& path)
{
  std::ifstream in(path, std::ios::binary);
  if (!in)
  {
    this->LastErrorMessage = "Cannot open file: " + path;
    return false;
  }
  std::ostringstream content;
  content << in.rdbuf();
  const std::string json = content.str();

  std::string format;
  if (!ExtractStringField(json, "format", format) || format != "TimStudioDentalImplantPlacements")
  {
    this->LastErrorMessage = "Not a TimStudio implant placement file: " + path;
    return false;
  }
  double version = 0.0;
  if (!ExtractNumberField(json, "version", version) || version > 1.0)
  {
    this->LastErrorMessage = "Unsupported file version in: " + path;
    return false;
  }

  // Parse placements array (flat objects).
  std::vector<Placement> loaded;
  size_t arrStart = json.find("\"placements\"");
  if (arrStart == std::string::npos)
  {
    this->LastErrorMessage = "Missing placements array in: " + path;
    return false;
  }
  arrStart = json.find('[', arrStart);
  size_t arrEnd = json.find(']', arrStart);
  if (arrStart == std::string::npos || arrEnd == std::string::npos)
  {
    this->LastErrorMessage = "Malformed placements array in: " + path;
    return false;
  }
  const std::string arr = json.substr(arrStart + 1, arrEnd - arrStart - 1);

  size_t objStart = 0;
  while ((objStart = arr.find('{', objStart)) != std::string::npos)
  {
    const size_t objEnd = arr.find('}', objStart);
    if (objEnd == std::string::npos)
    {
      break;
    }
    const std::string obj = arr.substr(objStart, objEnd - objStart + 1);
    Placement p = {};
    double px = 0, py = 0, pz = 0, rz = 0;
    if (ExtractStringField(obj, "code", p.ImplantCode) &&
        ExtractStringField(obj, "label", p.Label) &&
        ExtractNumberField(obj, "positionX", px) &&
        ExtractNumberField(obj, "positionY", py) &&
        ExtractNumberField(obj, "positionZ", pz) &&
        ExtractNumberField(obj, "rotationZDeg", rz))
    {
      p.PositionRAS[0] = px;
      p.PositionRAS[1] = py;
      p.PositionRAS[2] = pz;
      p.RotationZDeg = rz;
      loaded.push_back(p);
    }
    objStart = objEnd + 1;
  }

  // Validate every loaded placement against the catalog before committing;
  // on any failure the state is restored from the undo snapshot.
  const std::vector<Placement> previousState = this->Placements;
  for (const auto& p : loaded)
  {
    if (!this->SetPlacement(p))
    {
      this->Placements = previousState;
      this->LastErrorMessage = "Loaded placement invalid: " + this->LastErrorMessage;
      return false;
    }
  }
  return true;
}