#include "vtkDentalAtomicFileWriter.h"

#include <vtkObjectFactory.h>

#include <cstdio>
#include <fstream>
#include <vector>

vtkStandardNewMacro(vtkDentalAtomicFileWriter);

//----------------------------------------------------------------------------
vtkDentalAtomicFileWriter::vtkDentalAtomicFileWriter() = default;

//----------------------------------------------------------------------------
bool vtkDentalAtomicFileWriter::WriteAtomic(const std::string& path, const std::vector<char>& bytes)
{
  this->LastErrorMessage.clear();
  if (path.empty())
  {
    this->LastErrorMessage = "Cannot write atomic file: empty path.";
    return false;
  }
  const std::string tmp = path + ".tmp";

  // Step 1: write temp file.
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out)
    {
      this->LastErrorMessage = "Cannot open temporary file: " + tmp;
      return false;
    }
    if (!bytes.empty())
    {
      out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    out.flush();
    if (!out)
    {
      std::remove(tmp.c_str());
      this->LastErrorMessage = "Write failed: " + tmp;
      return false;
    }
  }

  // Step 2: verify by re-reading.
  {
    std::ifstream in(tmp, std::ios::binary);
    std::vector<char> back((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (back != bytes)
    {
      std::remove(tmp.c_str());
      this->LastErrorMessage = "Verification failed for: " + tmp;
      return false;
    }
  }

  // Step 3: atomic-ish replace.
  std::remove(path.c_str());
  if (std::rename(tmp.c_str(), path.c_str()) != 0)
  {
    std::remove(tmp.c_str());
    this->LastErrorMessage = "Rename failed: " + tmp + " -> " + path;
    return false;
  }
  return true;
}

//----------------------------------------------------------------------------
bool vtkDentalAtomicFileWriter::WriteAtomicText(const std::string& path, const std::string& text)
{
  const std::vector<char> bytes(text.begin(), text.end());
  return this->WriteAtomic(path, bytes);
}