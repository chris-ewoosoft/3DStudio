/**
 * @class   vtkDentalCaseStore
 * @brief   Case manifest persistence for TimStudio Dental 3D (T018, plan 4.2).
 *
 * A "case" groups the DICOM source, transforms, units and identifiers of one
 * patient scan session. The store writes a JSON manifest atomically:
 *   1. write to <dir>/<id>.manifest.tmp
 *   2. verify the temp file is readable and complete
 *   3. rename over <dir>/<id>.manifest.json
 * so an interrupted write never corrupts an existing manifest.
 *
 * Manifest fields (versioned):
 *   formatVersion, caseId, dicomSourcePath, units, transformMatrix (RAS),
 *   createdAtUtc, notes.
 */

#ifndef vtkDentalCaseStore_h
#define vtkDentalCaseStore_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkDentalIOExport.h"

class VTK_DENTALIO_EXPORT vtkDentalCaseStore : public vtkObject
{
public:
  /// Current manifest format version written by this build.
  static const int CurrentFormatVersion = 1;

  static vtkDentalCaseStore* New();
  vtkTypeMacro(vtkDentalCaseStore, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Directory holding case manifests (one .json per case).
  vtkSetStringMacro(CaseDirectory);
  vtkGetStringMacro(CaseDirectory);

  /// Save a manifest atomically. Returns false and sets the error message on
  /// failure (unwritable dir, invalid id, IO error). The manifest is written
  /// to a temp file, re-read for verification, then renamed into place.
  bool SaveManifest(const std::string& caseId,
    const std::string& dicomSourcePath,
    const std::string& units,
    const double transformRAS[16],
    const std::string& notes);

  /// Load a manifest by case id. Returns false if missing or invalid.
  /// transformRAS receives 16 doubles (row-major 4x4) when non-null.
  bool LoadManifest(const std::string& caseId,
    std::string& dicomSourcePath,
    std::string& units,
    double transformRAS[16],
    std::string& notes,
    int& formatVersion);

  /// List case ids present in the case directory.
  std::vector<std::string> ListCases() const;

  /// Check whether a case manifest exists.
  bool CaseExists(const std::string& caseId) const;

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkDentalCaseStore();
  ~vtkDentalCaseStore() override;

  char* CaseDirectory;
  std::string LastErrorMessage;

  std::string ManifestPath(const std::string& caseId) const;
  static bool IsValidCaseId(const std::string& caseId);

private:
  vtkDentalCaseStore(const vtkDentalCaseStore&) = delete;
  void operator=(const vtkDentalCaseStore&) = delete;
};

#endif