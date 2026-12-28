/**
 * @class   vtkDentalJsonFileIO
 * @brief   JSON text file I/O helpers for TimStudio Dental 3D.
 *
 * Atomic saving via vtkDentalAtomicFileWriter plus whole-file text loading.
 */

#ifndef vtkDentalJsonFileIO_h
#define vtkDentalJsonFileIO_h

#include <vtkObject.h>

#include <string>

#include "vtkDentalSupportExport.h"

class VTK_DENTAL_SUPPORT_EXPORT vtkDentalJsonFileIO : public vtkObject
{
public:
  static vtkDentalJsonFileIO* New();
  vtkTypeMacro(vtkDentalJsonFileIO, vtkObject);

  /// Save UTF-8 text atomically (tmp -> verify -> rename).
  bool SaveAtomic(const std::string& path, const std::string& jsonText);

  /// Read the whole file into outText. Returns false if it cannot be opened/read.
  bool LoadText(const std::string& path, std::string& outText);

protected:
  vtkDentalJsonFileIO();
  ~vtkDentalJsonFileIO() override = default;

private:
  vtkDentalJsonFileIO(const vtkDentalJsonFileIO&) = delete;
  void operator=(const vtkDentalJsonFileIO&) = delete;
};

#endif