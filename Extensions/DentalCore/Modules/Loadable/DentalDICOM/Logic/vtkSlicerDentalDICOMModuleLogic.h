/**
 * @class   vtkSlicerDentalDICOMModuleLogic
 * @brief   Series selection and validation logic for the TimStudio Dental DICOM module (T011).
 *
 * Skeleton implementation: validates a list of candidate DICOM slices
 * (direction cosines, spacing, dimensions) and reports missing slices,
 * inconsistent orientation and unsupported data, as required by plan 3.1.
 * Full DCMTK-backed loading is wired in when the legacy sample data (T007) is available.
 */

#ifndef vtkSlicerDentalDICOMModuleLogic_h
#define vtkSlicerDentalDICOMModuleLogic_h

#include <vtkObject.h>

#include <string>
#include <vector>

#include "vtkSlicerDentalDICOMModuleLogicExport.h"

class VTK_SLICER_DENTALDICOM_MODULE_LOGIC_EXPORT vtkSlicerDentalDICOMModuleLogic : public vtkObject
{
public:
  static vtkSlicerDentalDICOMModuleLogic* New();
  vtkTypeMacro(vtkSlicerDentalDICOMModuleLogic, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// A single candidate slice description used by the validation skeleton.
  struct SliceInfo
  {
    std::string InstanceUID;
    int InstanceNumber = -1;
    // ImageOrientationPatient (row cosines followed by column cosines, 6 doubles).
    double RowCosines[3] = {0.0, 0.0, 0.0};
    double ColumnCosines[3] = {0.0, 0.0, 0.0};
    // PixelSpacing (row spacing, column spacing).
    double PixelSpacing[2] = {0.0, 0.0};
    int ColumnsDim = 0;
    int RowsDim = 0;
    // TransferSyntaxUID or pixel format; empty means unknown.
    std::string PixelFormat;
  };

  /// One validation finding produced by ValidateSeries.
  struct Finding
  {
    enum Severity { Info, Warning, Error };
    Severity severity = Info;
    std::string code; // e.g. MissingSlice, InconsistentDirection, UnsupportedData
    std::string message;
  };

  /// Validate a series description:
  ///  - detects gaps in InstanceNumber sequence (missing slices),
  ///  - checks direction cosines are orthonormal and consistent across slices,
  ///  - rejects unsupported pixel formats / degenerate spacing / sizes.
  /// Returns the findings list; a series is loadable if it has no Error findings.
  void ValidateSeries(const std::vector<SliceInfo>& slices, std::vector<Finding>& findings);

  /// Convenience: true if the series can be loaded (no Error findings).
  bool IsSeriesLoadable(const std::vector<SliceInfo>& slices);

protected:
  vtkSlicerDentalDICOMModuleLogic();
  ~vtkSlicerDentalDICOMModuleLogic() override = default;

private:
  vtkSlicerDentalDICOMModuleLogic(const vtkSlicerDentalDICOMModuleLogic&) = delete;
  void operator=(const vtkSlicerDentalDICOMModuleLogic&) = delete;
};

#endif