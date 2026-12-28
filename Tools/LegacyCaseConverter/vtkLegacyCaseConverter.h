/**
 * @class   vtkLegacyCaseConverter
 * @brief   Legacy case converter (T009, plan 2.2).
 *
 * Scope and ordering rules (T009):
 *  - Conversion happens per legacy version; each object category is
 *    converted in a fixed order: measurements and arch first, then implant,
 *    then mesh and segmentation -- but only when the corresponding module
 *    is ready.
 *  - A per-object conversion report is produced; the converter REFUSES to
 *    mark the conversion complete when any object is missing or failed.
 *  - The converter never mutates the source case (read-only via
 *    vtkLegacyCaseReader) and writes only to the new output directory.
 */

#ifndef vtkLegacyCaseConverter_h
#define vtkLegacyCaseConverter_h

#include "vtkLegacyCaseReader.h"

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

class vtkLegacyCaseConverter : public vtkObject
{
public:
  /// Conversion state of one object category.
  enum class ObjectState
  {
    NotAttempted = 0,
    Converted,
    Failed,
    ModuleNotReady
  };

  /// Per-object report entry.
  struct ReportEntry
  {
    std::string ObjectId;
    std::string ObjectType;
    ObjectState State = ObjectState::NotAttempted;
    std::string Detail;
  };

  static vtkLegacyCaseConverter* New();
  vtkTypeMacro(vtkLegacyCaseConverter, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Set the module readiness flags. Conversion of a category whose module
  /// is not ready is skipped and reported as ModuleNotReady (never silently
  /// treated as success).
  void SetModuleReadiness(const std::string& module, bool ready);

  /// Convert a legacy case opened through `reader`. Returns false when any
  /// object failed or a required module was not ready -- in that case the
  /// conversion is NOT marked complete.
  bool Convert(vtkLegacyCaseReader& reader, const std::string& outputDir);

  /// True when Convert() completed with every object converted.
  bool IsComplete() const { return this->Complete; }

  /// Per-object report.
  const std::vector<ReportEntry>& GetReport() const { return this->Report; }

  /// Render the report as plain text.
  std::string RenderReport() const;

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkLegacyCaseConverter();
  ~vtkLegacyCaseConverter() override;

  std::vector<ReportEntry> Report;
  bool Complete = false;
  std::string LastErrorMessage;

private:
  vtkLegacyCaseConverter(const vtkLegacyCaseConverter&) = delete;
  void operator=(const vtkLegacyCaseConverter&) = delete;
};

#endif