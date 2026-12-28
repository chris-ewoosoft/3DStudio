/**
 * @file    vtkDentalJsonFields.h
 * @brief   Minimal, header-only field extractors for the flat JSON objects
 *          written by TimStudio Dental 3D (manifests, placement files,
 *          segmentation metadata).
 *
 * Scope: flat objects and one-level arrays of flat objects only -- exactly
 * what the TimStudio writers emit. Not a general JSON parser; use a real
 * parser (e.g. vtkJson) if input may be arbitrary JSON.
 *
 * Guarantees over the previous per-module copies:
 *  - String extraction decodes \" \\ \n \r \t escapes.
 *  - Number extraction never throws: malformed values return false.
 */

#ifndef vtkDentalJsonFields_h
#define vtkDentalJsonFields_h

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <sstream>
#include <string>
#include <vector>

namespace vtkDentalJsonFields
{

/// Extract a string value for "key". Decodes common escape sequences.
inline bool ExtractStringField(const std::string& json, const std::string& key, std::string& value)
{
  const std::string pat = "\"" + key + "\"";
  const size_t k = json.find(pat);
  if (k == std::string::npos)
  {
    return false;
  }
  size_t p = json.find(':', k);
  if (p == std::string::npos)
  {
    return false;
  }
  ++p;
  while (p < json.size() && (json[p] == ' ' || json[p] == '\t'))
  {
    ++p;
  }
  if (p >= json.size() || json[p] != '"')
  {
    return false;
  }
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
        default: acc += json[p]; break;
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

/// Extract a double value for "key". Returns false on missing/malformed
/// values (never throws).
inline bool ExtractNumberField(const std::string& json, const std::string& key, double& value)
{
  const std::string pat = "\"" + key + "\"";
  const size_t k = json.find(pat);
  if (k == std::string::npos)
  {
    return false;
  }
  size_t p = json.find(':', k);
  if (p == std::string::npos)
  {
    return false;
  }
  ++p;
  while (p < json.size() && (json[p] == ' ' || json[p] == '\t'))
  {
    ++p;
  }
  try
  {
    size_t consumed = 0;
    value = std::stod(json.substr(p), &consumed);
    if (consumed == 0)
    {
      return false;
    }
  }
  catch (const std::exception&)
  {
    return false;
  }
  return true;
}

/// Extract an integer value for "key". Returns false on missing/malformed
/// values (never throws).
inline bool ExtractIntField(const std::string& json, const std::string& key, int& value)
{
  double d = 0.0;
  if (!ExtractNumberField(json, key, d))
  {
    return false;
  }
  value = static_cast<int>(d);
  return true;
}

/// Extract an array of doubles for "key": [n1, n2, ...]. Returns false if
/// missing or malformed; never throws.
inline bool ExtractDoubleArray(const std::string& json, const std::string& key, std::vector<double>& values)
{
  const std::string pat = "\"" + key + "\"";
  const size_t k = json.find(pat);
  if (k == std::string::npos)
  {
    return false;
  }
  size_t p = json.find('[', k);
  if (p == std::string::npos)
  {
    return false;
  }
  const size_t end = json.find(']', p);
  if (end == std::string::npos)
  {
    return false;
  }
  const std::string body = json.substr(p + 1, end - p - 1);
  std::istringstream ss(body);
  std::string token;
  values.clear();
  while (std::getline(ss, token, ','))
  {
    const size_t b = token.find_first_not_of(" \t\r\n");
    const size_t e = token.find_last_not_of(" \t\r\n");
    if (b == std::string::npos)
    {
      continue;
    }
    double v = 0.0;
    try
    {
      size_t consumed = 0;
      v = std::stod(token.substr(b, e - b + 1), &consumed);
      if (consumed == 0)
      {
        return false;
      }
    }
    catch (const std::exception&)
    {
      return false;
    }
    values.push_back(v);
  }
  return !values.empty();
}

} // namespace vtkDentalJsonFields

#endif