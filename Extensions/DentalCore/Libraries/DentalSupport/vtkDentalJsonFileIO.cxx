#include "vtkDentalJsonFileIO.h"

#include "vtkDentalAtomicFileWriter.h"

#include <vtkObjectFactory.h>

#include <fstream>
#include <sstream>

vtkStandardNewMacro(vtkDentalJsonFileIO);

//----------------------------------------------------------------------------
vtkDentalJsonFileIO::vtkDentalJsonFileIO() = default;

//----------------------------------------------------------------------------
bool vtkDentalJsonFileIO::SaveAtomic(const std::string& path, const std::string& jsonText)
{
  vtkDentalAtomicFileWriter* writer = vtkDentalAtomicFileWriter::New();
  const bool ok = writer->WriteAtomicText(path, jsonText);
  writer->Delete();
  return ok;
}

//----------------------------------------------------------------------------
bool vtkDentalJsonFileIO::LoadText(const std::string& path, std::string& outText)
{
  std::ifstream in(path, std::ios::binary);
  if (!in)
  {
    return false;
  }
  std::ostringstream buffer;
  buffer << in.rdbuf();
  if (in.bad())
  {
    return false;
  }
  outText = buffer.str();
  return true;
}