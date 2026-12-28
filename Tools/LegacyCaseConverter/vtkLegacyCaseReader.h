/**
 * @class   vtkLegacyCaseReader
 * @brief   Read-only legacy case reader (T008, plan 2.2).
 *
 * Scope:
 *  - Reads ONLY: no mutation of the source case, no writing back.
 *  - Exports a catalog of objects (volumes, markups, meshes) and their
 *    coordinate frames so T010 (CoordinateService) can be cross-checked.
 *  - When the legacy format specification or a valid API is missing, the
 *    reader MUST report a blocking error instead of guessing (T008 rule).
 *
 * The concrete legacy parsing is deliberately left unimplemented: the
 * reader validates its inputs and reports the blocking condition, which is
 * the required behavior until the format spec (T001/T007) is available.
 */

#ifndef vtkLegacyCaseReader_h
#define vtkLegacyCaseReader_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

class vtkLegacyCaseReader : public vtkObject
{
public:
  /// One catalog entry exported from a legacy case.
  struct CatalogEntry
  {
    std::string ObjectId;      ///< legacy object identifier
    std::string ObjectType;   ///< volume | markups | mesh | transform
    std::string CoordinateFrame; ///< frame name as recorded in the legacy file
    std::string Units;        ///< units as recorded; empty when unknown
    std::string Evidence;     ///< where the entry was found (file/section)
  };

  static vtkLegacyCaseReader* New();
  vtkTypeMacro(vtkLegacyCaseReader, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Open a legacy case file (read-only). Returns false when the format
  /// specification or API is missing -- the caller must treat this as a
  /// blocker, not as an empty result.
  bool OpenReadOnly(const std::string& path);

  /// Export the object catalog. Empty when OpenReadOnly failed.
  const std::vector<CatalogEntry>& GetCatalog() const { return this->Catalog; }

  /// True when the reader has a valid format specification / API to parse
  /// with. Currently always false until T001/T007 deliver the spec.
  bool HasFormatSpecification() const { return this->HasSpec; }

  /// Close the case; the reader returns to the closed state.
  void Close();

  /// True when a case is open and contains data.
  bool IsOpenHasData() const { return this->IsOpen; }

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkLegacyCaseReader();
  ~vtkLegacyCaseReader() override;

  std::vector<CatalogEntry> Catalog;
  bool HasSpec = false;
  bool IsOpen = false;
  std::string LastErrorMessage;

private:
  vtkLegacyCaseReader(const vtkLegacyCaseReader&) = delete;
  void operator=(const vtkLegacyCaseReader&) = delete;
};

#endif