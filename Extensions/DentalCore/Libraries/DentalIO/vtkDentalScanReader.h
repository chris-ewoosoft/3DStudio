/**
 * @class   vtkDentalScanReader
 * @brief   Surface scan reader for STL / PLY / OBJ with explicit unit and
 *          orientation confirmation (T028, plan 5.2).
 *
 * Design rules:
 *  - STL and OBJ carry NO unit metadata; the reader REQUIRES the caller to
 *    confirm units before the geometry is trusted (GetUnitsConfirmed()).
 *  - PLY may carry comment metadata; when absent the same confirmation is
 *    required.
 *  - The reader reports the detected axis orientation so the caller can
 *    confirm it; nothing is silently assumed.
 */

#ifndef vtkDentalScanReader_h
#define vtkDentalScanReader_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <string>
#include <vector>

#include "vtkDentalIOExport.h"

class VTK_DENTALIO_EXPORT vtkDentalScanReader : public vtkObject
{
public:
  static vtkDentalScanReader* New();
  vtkTypeMacro(vtkDentalScanReader, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Load a surface file. Supported extensions: .stl, .ply, .obj.
  /// Returns true on success; failure details in GetLastErrorMessage().
  bool Read(const std::string& path);

  /// Load with caller-confirmed units ("mm" or "m") and orientation note.
  /// When confirmUnits is false and the file has no embedded unit metadata,
  /// Read returns false and requires confirmation (T028 rule).
  bool ReadWithConfirmation(const std::string& path, const std::string& confirmedUnits);

  /// True when the geometry has been confirmed by the caller.
  bool GetUnitsConfirmed() const { return this->UnitsConfirmed; }

  /// Units of the loaded geometry after confirmation ("mm" or "m").
  const std::string& GetUnits() const { return this->Units; }

  /// Points in file order (x, y, z triples). For indexed formats the points
  /// are returned de-indexed in triangle order.
  const std::vector<double>& GetPoints() const { return this->Points; }

  /// Triangle connectivity (indices into GetPoints), empty for point clouds.
  const std::vector<int>& GetTriangles() const { return this->Triangles; }

  /// Detected dominant axis of the scan (0=X, 1=Y, 2=Z) or -1 when unknown.
  int GetDominantAxis() const { return this->DominantAxis; }

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkDentalScanReader();
  ~vtkDentalScanReader() override;

  bool ReadSTL(const std::string& path);
  bool ReadPLY(const std::string& path);
  bool ReadOBJ(const std::string& path);

  std::vector<double> Points;
  std::vector<int> Triangles;
  std::string Units;
  bool UnitsConfirmed = false;
  int DominantAxis = -1;
  std::string LastErrorMessage;

private:
  vtkDentalScanReader(const vtkDentalScanReader&) = delete;
  void operator=(const vtkDentalScanReader&) = delete;
};

#endif