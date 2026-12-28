/**
 * @class   vtkDentalAtomicFileWriter
 * @brief   Atomic file writing helper for TimStudio Dental 3D.
 *
 * Writes data to "<path>.tmp", verifies it by reading it back, then renames
 * it into place. On any failure the temporary file is removed and false is
 * returned; a human-readable explanation is available via
 * GetLastErrorMessage().
 */

#ifndef vtkDentalAtomicFileWriter_h
#define vtkDentalAtomicFileWriter_h

#include <vtkObject.h>

#include <string>
#include <vector>

#include "vtkDentalSupportExport.h"

class VTK_DENTAL_SUPPORT_EXPORT vtkDentalAtomicFileWriter : public vtkObject
{
public:
  static vtkDentalAtomicFileWriter* New();
  vtkTypeMacro(vtkDentalAtomicFileWriter, vtkObject);

  /// Write raw bytes atomically: tmp -> verify -> rename.
  /// Returns false and sets LastErrorMessage on any failure.
  bool WriteAtomic(const std::string& path, const std::vector<char>& bytes);

  /// Same as WriteAtomic for UTF-8 text content.
  bool WriteAtomicText(const std::string& path, const std::string& text);

  /// Last error message (empty if the last operation succeeded).
  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkDentalAtomicFileWriter();
  ~vtkDentalAtomicFileWriter() override = default;

  std::string LastErrorMessage;

private:
  vtkDentalAtomicFileWriter(const vtkDentalAtomicFileWriter&) = delete;
  void operator=(const vtkDentalAtomicFileWriter&) = delete;
};

#endif