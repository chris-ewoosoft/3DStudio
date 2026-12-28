#include "vtkLegacyCaseReader.h"

#include <fstream>

vtkStandardNewMacro(vtkLegacyCaseReader);

//----------------------------------------------------------------------------
vtkLegacyCaseReader::vtkLegacyCaseReader() = default;

//----------------------------------------------------------------------------
vtkLegacyCaseReader::~vtkLegacyCaseReader() = default;

//----------------------------------------------------------------------------
void vtkLegacyCaseReader::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "HasFormatSpecification: " << this->HasSpec << "\n";
  os << indent << "IsOpen: " << this->IsOpen << "\n";
  os << indent << "CatalogEntries: " << this->Catalog.size() << "\n";
}

//----------------------------------------------------------------------------
bool vtkLegacyCaseReader::OpenReadOnly(const std::string& path)
{
  this->Close();
  std::ifstream in(path, std::ios::binary);
  if (!in)
  {
    this->LastErrorMessage = "Cannot open legacy case file: " + path;
    return false;
  }
  // T008 rule: without a format specification or a valid legacy API, the
  // reader must report a blocker instead of guessing the layout.
  if (!this->HasSpec)
  {
    this->LastErrorMessage =
      "BLOCKED: legacy case format specification (T001/T007) or a valid legacy "
      "API is not available; refusing to guess the file layout.";
    return false;
  }
  this->IsOpen = true;
  return true;
}

//----------------------------------------------------------------------------
void vtkLegacyCaseReader::Close()
{
  this->IsOpen = false;
  this->Catalog.clear();
}