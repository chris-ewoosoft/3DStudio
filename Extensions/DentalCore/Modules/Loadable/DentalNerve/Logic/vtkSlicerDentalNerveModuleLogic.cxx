#include "vtkSlicerDentalNerveModuleLogic.h"

#include <vtkMath.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

vtkStandardNewMacro(vtkSlicerDentalNerveModuleLogic);

//----------------------------------------------------------------------------
vtkSlicerDentalNerveModuleLogic::vtkSlicerDentalNerveModuleLogic() = default;

//----------------------------------------------------------------------------
vtkSlicerDentalNerveModuleLogic::~vtkSlicerDentalNerveModuleLogic() = default;

//----------------------------------------------------------------------------
void vtkSlicerDentalNerveModuleLogic::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "PathwayPoints: " << this->Pathway.size() << "\n";
}

//----------------------------------------------------------------------------
void vtkSlicerDentalNerveModuleLogic::BeginPathway()
{
  this->Pathway.clear();
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalNerveModuleLogic::AppendPoint(const PathPoint& point)
{
  for (int i = 0; i < 3; ++i)
  {
    if (!std::isfinite(point.PositionRAS[i]))
    {
      this->LastErrorMessage = "Nerve point position contains non-finite values.";
      return false;
    }
  }
  if (!std::isfinite(point.RadiusMM) || point.RadiusMM <= 0.0)
  {
    this->LastErrorMessage = "Nerve radius must be positive (mm).";
    return false;
  }
  this->Pathway.push_back(point);
  return true;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalNerveModuleLogic::UpdatePoint(size_t index, const PathPoint& point)
{
  if (index >= this->Pathway.size())
  {
    this->LastErrorMessage = "Nerve point index out of range.";
    return false;
  }
  for (int i = 0; i < 3; ++i)
  {
    if (!std::isfinite(point.PositionRAS[i]))
    {
      this->LastErrorMessage = "Nerve point position contains non-finite values.";
      return false;
    }
  }
  if (!std::isfinite(point.RadiusMM) || point.RadiusMM <= 0.0)
  {
    this->LastErrorMessage = "Nerve radius must be positive (mm).";
    return false;
  }
  this->Pathway[index] = point;
  return true;
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalNerveModuleLogic::RemovePoint(size_t index)
{
  if (index >= this->Pathway.size())
  {
    this->LastErrorMessage = "Nerve point index out of range.";
    return false;
  }
  this->Pathway.erase(this->Pathway.begin() + static_cast<std::ptrdiff_t>(index));
  return true;
}

//----------------------------------------------------------------------------
double vtkSlicerDentalNerveModuleLogic::GetPathwayLengthMM() const
{
  double length = 0.0;
  for (size_t i = 1; i < this->Pathway.size(); ++i)
  {
    const double* a = this->Pathway[i - 1].PositionRAS;
    const double* b = this->Pathway[i].PositionRAS;
    const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
    length += std::sqrt(dx * dx + dy * dy + dz * dz);
  }
  return length;
}

//----------------------------------------------------------------------------
void vtkSlicerDentalNerveModuleLogic::ProjectToPlane(
  const double planePointRAS[3], const double normal[3],
  double toleranceMM, std::vector<std::pair<double, double>>& uv) const
{
  uv.clear();
  if (planePointRAS == nullptr || normal == nullptr)
  {
    return;
  }
  // Build an orthonormal basis (u, v) of the plane.
  double n[3] = { normal[0], normal[1], normal[2] };
  const double nLen = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
  if (nLen <= vtkMath::DoubleEpsilon())
  {
    this->LastErrorMessage = "Plane normal is degenerate.";
    return;
  }
  n[0] /= nLen; n[1] /= nLen; n[2] /= nLen;

  // Pick a helper vector not parallel to n.
  double helper[3] = { 1.0, 0.0, 0.0 };
  if (std::fabs(n[0]) > 0.9)
  {
    helper[0] = 0.0; helper[1] = 1.0; helper[2] = 0.0;
  }
  double u[3];
  vtkMath::Cross(helper, n, u);
  vtkMath::Normalize(u);
  double v[3];
  vtkMath::Cross(n, u, v);

  for (const auto& p : this->Pathway)
  {
    const double dx = p.PositionRAS[0] - planePointRAS[0];
    const double dy = p.PositionRAS[1] - planePointRAS[1];
    const double dz = p.PositionRAS[2] - planePointRAS[2];
    const double dist = std::fabs(dx * n[0] + dy * n[1] + dz * n[2]);
    if (dist > toleranceMM)
    {
      continue;
    }
    uv.emplace_back(dx * u[0] + dy * u[1] + dz * u[2],
                   dx * v[0] + dy * v[1] + dz * v[2]);
  }
}

//----------------------------------------------------------------------------
bool vtkSlicerDentalNerveModuleLogic::Save(const std::string& path) const
{
  std::ostringstream json;
  json << "{\n";
  json << "  \"format\": \"TimStudioDentalNervePathway\",\n";
  json << "  \"version\": 1,\n";
  json << "  \"points\": [\n";
  for (size_t i = 0; i < this->Pathway.size(); ++i)
  {
    const PathPoint& p = this->Pathway[i];
    json << "    { \"x\": " << p.PositionRAS[0]
         << ", \"y\": " << p.PositionRAS[1]
         << ", \"z\": " << p.PositionRAS[2]
         << ", \"radiusMM\": " << p.RadiusMM << " }";
    if (i + 1 < this->Pathway.size())
    {
      json << ",";
    }
    json << "\n";
  }
  json << "  ]\n}\n";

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
bool vtkSlicerDentalNerveModuleLogic::Load(const std::string& path)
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

  if (json.find("\"TimStudioDentalNervePathway\"") == std::string::npos)
  {
    this->LastErrorMessage = "Not a TimStudio nerve pathway file: " + path;
    return false;
  }

  std::vector<PathPoint> loaded;
  size_t arrStart = json.find("\"points\"");
  if (arrStart == std::string::npos)
  {
    this->LastErrorMessage = "Missing points array in: " + path;
    return false;
  }
  arrStart = json.find('[', arrStart);
  size_t arrEnd = json.find(']', arrStart);
  if (arrStart == std::string::npos || arrEnd == std::string::npos)
  {
    this->LastErrorMessage = "Malformed points array in: " + path;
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
    PathPoint p = {};
    double x = 0, y = 0, z = 0, r = 0;
    auto num = [&](const char* key, double& out) -> bool {
      const std::string pat = std::string("\"") + key + "\"";
      size_t pos = obj.find(pat);
      if (pos == std::string::npos)
      {
        return false;
      }
      pos = obj.find(':', pos);
      if (pos == std::string::npos)
      {
        return false;
      }
      try
      {
        out = std::stod(obj.substr(pos + 1));
        return true;
      }
      catch (const std::exception&)
      {
        return false;
      }
    };
    if (num("x", x) && num("y", y) && num("z", z) && num("radiusMM", r))
    {
      p.PositionRAS[0] = x;
      p.PositionRAS[1] = y;
      p.PositionRAS[2] = z;
      p.RadiusMM = r;
      loaded.push_back(p);
    }
    objStart = objEnd + 1;
  }

  const std::vector<PathPoint> previous = this->Pathway;
  for (const auto& p : loaded)
  {
    if (!this->AppendPoint(p))
    {
      this->Pathway = previous;
      this->LastErrorMessage = "Loaded nerve point invalid: " + this->LastErrorMessage;
      return false;
    }
  }
  return true;
}