#include "vtkDentalCaseStore.h"

#include <vtkVersion.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

vtkStandardNewMacro(vtkDentalCaseStore);

namespace
{
std::string EscapeJson(const std::string& s)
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
    default: out += c;
    }
  }
  return out;
}

// Minimal JSON string-field extractor (no external dependency).
bool ExtractStringField(const std::string& json, const std::string& key, std::string& value)
{
  const std::string pat = "\"" + key + "\"";
  const size_t k = json.find(pat);
  if (json.npos == k) { return false; }
  size_t p = json.find(':', k);
  if (json.npos == p) { return false; }
  ++p;
  while (p < json.size() && (json[p] == ' ' || json[p] == '\t')) { ++p; }
  if (p >= json.size() || json[p] != '"') { return false; }
  ++p;
  std::string acc;
  while (p < json.size() && json[p] != '"')
  {
    if (json[p] == '\\' && p + 1 < json.size())
    {
      ++p;
      switch (json[p])
      {
      case 'n': acc += '\n'; break;
      case 'r': acc += '\r'; break;
      case 't': acc += '\t'; break;
      default: acc += json[p];
      }
    }
    else
    {
      acc += json[p];
    }
    ++p;
  }
  value = acc;
  return true;
}

bool ExtractDoubleArray(const std::string& json, const std::string& key, std::vector<double>& values)
{
  const std::string pat = "\"" + key + "\"";
  const size_t k = json.find(pat);
  if (json.npos == k) { return false; }
  size_t p = json.find('[', k);
  if (json.npos == p) { return false; }
  ++p;
  const size_t end = json.find(']', p);
  if (json.npos == end) { return false; }
  const std::string body = json.substr(p, end - p);
  std::istringstream ss(body);
  std::string token;
  values.clear();
  while (std::getline(ss, token, ','))
  {
    // trim
    size_t b = token.find_first_not_of(" \t\r\n");
    size_t e = token.find_last_not_of(" \t\r\n");
    if (b == std::string::npos) { continue; }
    values.push_back(std::stod(token.substr(b, e - b + 1)));
  }
  return !values.empty();
}
}

vtkDentalCaseStore::vtkDentalCaseStore()
{
  this->CaseDirectory = nullptr;
}

vtkDentalCaseStore::~vtkDentalCaseStore()
{
  delete[] this->CaseDirectory;
}

void vtkDentalCaseStore::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "CaseDirectory: " << (this->CaseDirectory ? this->CaseDirectory : "(null)") << "\n";
  if (!this->LastErrorMessage.empty())
  {
    os << indent << "LastError: " << this->LastErrorMessage << "\n";
  }
}

bool vtkDentalCaseStore::IsValidCaseId(const std::string& caseId)
{
  if (caseId.empty() || caseId.size() > 128) { return false; }
  for (char c : caseId)
  {
    const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
    if (!ok) { return false; }
  }
  return true;
}

std::string vtkDentalCaseStore::ManifestPath(const std::string& caseId) const
{
  return std::string(this->CaseDirectory ? this->CaseDirectory : "") + "/" + caseId + ".manifest.json";
}

bool vtkDentalCaseStore::CaseExists(const std::string& caseId) const
{
  if (!this->CaseDirectory || !IsValidCaseId(caseId)) { return false; }
  return fs::exists(ManifestPath(caseId));
}

bool vtkDentalCaseStore::SaveManifest(const std::string& caseId,
  const std::string& dicomSourcePath,
  const std::string& units,
  const double transformRAS[16],
  const std::string& notes)
{
  this->LastErrorMessage.clear();
  if (!this->CaseDirectory)
  {
    this->LastErrorMessage = "Case directory is not set.";
    return false;
  }
  if (!IsValidCaseId(caseId))
  {
    this->LastErrorMessage = "Invalid case id (allowed: letters, digits, _ - .).";
    return false;
  }
  if (transformRAS == nullptr)
  {
    this->LastErrorMessage = "Transform matrix is null.";
    return false;
  }

  std::error_code ec;
  fs::create_directories(this->CaseDirectory, ec);
  if (ec)
  {
    this->LastErrorMessage = "Cannot create case directory: " + ec.message();
    return false;
  }

  // Timestamp.
  const std::time_t now = std::time(nullptr);
  char ts[32];
#if defined(_WIN32)
  std::tm tmv;
  gmtime_s(&tmv, &now);
  std::strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", &tmv);
#else
  std::tm* tmv = std::gmtime(&now);
  std::strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", tmv);
#endif

  std::ostringstream json;
  json << "{\n";
  json << "  \"formatVersion\": " << CurrentFormatVersion << ",\n";
  json << "  \"caseId\": \"" << EscapeJson(caseId) << "\",\n";
  json << "  \"dicomSourcePath\": \"" << EscapeJson(dicomSourcePath) << "\",\n";
  json << "  \"units\": \"" << EscapeJson(units) << "\",\n";
  json << "  \"transformRAS\": [";
  for (int i = 0; i < 16; ++i)
  {
    json << transformRAS[i];
    if (i < 15) { json << ", "; }
  }
  json << "],\n";
  json << "  \"createdAtUtc\": \"" << ts << "\",\n";
  json << "  \"notes\": \"" << EscapeJson(notes) << "\"\n";
  json << "}\n";

  const std::string finalPath = ManifestPath(caseId);
  const std::string tmpPath = finalPath + ".tmp";

  // Step 1: write temp file.
  {
    std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
    if (!out)
    {
      this->LastErrorMessage = "Cannot open temp manifest for writing: " + tmpPath;
      return false;
    }
    out << json.str();
    out.close();
    if (out.fail())
    {
      std::remove(tmpPath.c_str());
      this->LastErrorMessage = "Write error on temp manifest.";
      return false;
    }
  }

  // Step 2: verify by re-reading.
  {
    std::ifstream in(tmpPath, std::ios::binary);
    std::ostringstream buffer;
    buffer << in.rdbuf();
    const std::string content = buffer.str();
    if (content.find("\"formatVersion\"") == std::string::npos ||
        content.find("\"caseId\"") == std::string::npos)
    {
      std::remove(tmpPath.c_str());
      this->LastErrorMessage = "Temp manifest verification failed (incomplete content).";
      return false;
    }
  }

  // Step 3: atomic-ish replace.
  std::remove(finalPath.c_str());
  if (std::rename(tmpPath.c_str(), finalPath.c_str()) != 0)
  {
    std::remove(tmpPath.c_str());
    this->LastErrorMessage = "Cannot rename temp manifest into place.";
    return false;
  }
  return true;
}

bool vtkDentalCaseStore::LoadManifest(const std::string& caseId,
  std::string& dicomSourcePath,
  std::string& units,
  double transformRAS[16],
  std::string& notes,
  int& formatVersion)
{
  this->LastErrorMessage.clear();
  if (!this->CaseDirectory)
  {
    this->LastErrorMessage = "Case directory is not set.";
    return false;
  }
  if (!IsValidCaseId(caseId))
  {
    this->LastErrorMessage = "Invalid case id.";
    return false;
  }
  const std::string path = ManifestPath(caseId);
  std::ifstream in(path, std::ios::binary);
  if (!in)
  {
    this->LastErrorMessage = "Manifest not found: " + path;
    return false;
  }
  std::ostringstream buffer;
  buffer << in.rdbuf();
  const std::string json = buffer.str();

  if (!ExtractStringField(json, "dicomSourcePath", dicomSourcePath))
  {
    this->LastErrorMessage = "Manifest missing dicomSourcePath.";
    return false;
  }
  if (!ExtractStringField(json, "units", units))
  {
    this->LastErrorMessage = "Manifest missing units.";
    return false;
  }
  if (!ExtractStringField(json, "notes", notes))
  {
    notes.clear();
  }

  std::vector<double> tf;
  if (!ExtractDoubleArray(json, "transformRAS", tf))
  {
    this->LastErrorMessage = "Manifest missing transformRAS.";
    return false;
  }
  if (tf.size() != 16)
  {
    this->LastErrorMessage = "Manifest transformRAS must have 16 elements.";
    return false;
  }
  if (transformRAS)
  {
    for (int i = 0; i < 16; ++i) { transformRAS[i] = tf[static_cast<size_t>(i)]; }
  }

  // formatVersion: extract integer.
  {
    const std::string pat = "\"formatVersion\"";
    const size_t k = json.find(pat);
    if (json.npos == k)
    {
      this->LastErrorMessage = "Manifest missing formatVersion.";
      return false;
    }
    size_t p = json.find(':', k);
    if (json.npos == p)
    {
      this->LastErrorMessage = "Malformed formatVersion.";
      return false;
    }
    ++p;
    try
    {
      formatVersion = std::stoi(json.substr(p));
    }
    catch (...)
    {
      this->LastErrorMessage = "Malformed formatVersion value.";
      return false;
    }
    if (formatVersion > CurrentFormatVersion)
    {
      this->LastErrorMessage = "Manifest format version " + std::to_string(formatVersion) +
        " is newer than supported (" + std::to_string(CurrentFormatVersion) + ").";
      return false;
    }
  }
  return true;
}

std::vector<std::string> vtkDentalCaseStore::ListCases() const
{
  std::vector<std::string> ids;
  if (!this->CaseDirectory) { return ids; }
  std::error_code ec;
  if (!fs::exists(this->CaseDirectory, ec)) { return ids; }
  for (const auto& entry : fs::directory_iterator(this->CaseDirectory, ec))
  {
    if (!entry.is_regular_file()) { continue; }
    const std::string name = entry.path().filename().string();
    const std::string suffix = ".manifest.json";
    if (name.size() > suffix.size() &&
        name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
    {
      ids.push_back(name.substr(0, name.size() - suffix.size()));
    }
  }
  std::sort(ids.begin(), ids.end());
  return ids;
}