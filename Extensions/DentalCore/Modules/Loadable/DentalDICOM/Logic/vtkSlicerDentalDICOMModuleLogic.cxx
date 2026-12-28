#include "vtkSlicerDentalDICOMModuleLogic.h"

#include <vtkIndent.h>
#include <vtkObjectFactory.h>

#include <algorithm>
#include <cmath>
#include <set>

vtkStandardNewMacro(vtkSlicerDentalDICOMModuleLogic);

namespace
{
// Pixel formats supported by the MVP (8-bit unsigned and 16-bit signed).
bool IsSupportedPixelFormat(const std::string& format)
{
  if (format.empty())
  {
    // Unknown format: allowed through as warning, rejected by caller policy.
    return true;
  }
  return format == "Monochrome8" || format == "Monochrome16"
    || format == "1.2.840.10008.1.2.0" // Implicit VR Little Endian
    || format == "1.2.840.10008.1.2.1" // Explicit VR Little Endian
    || format == "1.2.840.10008.1.2";  // Default Little Endian
}
}

vtkSlicerDentalDICOMModuleLogic::vtkSlicerDentalDICOMModuleLogic() = default;

void vtkSlicerDentalDICOMModuleLogic::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
}

void vtkSlicerDentalDICOMModuleLogic::ValidateSeries(const std::vector<SliceInfo>& slices,
  std::vector<Finding>& findings)
{
  findings.clear();
  if (slices.empty())
  {
    Finding f;
    f.severity = Finding::Error;
    f.code = "EmptySeries";
    f.message = "No DICOM slices selected.";
    findings.push_back(f);
    return;
  }

  // Reference orientation = first slice.
  const SliceInfo& reference = slices.front();
  double referenceCosines[9];
  for (int i = 0; i < 3; ++i)
  {
    referenceCosines[i] = reference.RowCosines[i];
    referenceCosines[3 + i] = reference.ColumnCosines[i];
  }

  // Orthonormality of the reference orientation.
  for (int i = 0; i < 3; ++i)
  {
    double norm = std::sqrt(referenceCosines[i] * referenceCosines[i]
      + referenceCosines[3 + i] * referenceCosines[3 + i]);
    if (std::abs(norm - 1.0) > 1e-4)
    {
      Finding f;
      f.severity = Finding::Error;
      f.code = "InvalidOrientation";
      f.message = "First slice has non-orthonormal direction cosines.";
      findings.push_back(f);
      break;
    }
  }

  std::set<int> instanceNumbers;
  for (size_t s = 0; s < slices.size(); ++s)
  {
    const SliceInfo& slice = slices[s];

    // Per-slice geometry checks.
    if (slice.ColumnsDim <= 0 || slice.RowsDim <= 0)
    {
      Finding f;
      f.severity = Finding::Error;
      f.code = "UnsupportedData";
      f.message = "Slice " + std::to_string(s) + " has invalid dimensions ("
        + std::to_string(slice.ColumnsDim) + "x" + std::to_string(slice.RowsDim) + ").";
      findings.push_back(f);
    }
    if (!(slice.PixelSpacing[0] > 0.0 && std::isfinite(slice.PixelSpacing[0])
      && slice.PixelSpacing[1] > 0.0 && std::isfinite(slice.PixelSpacing[1])))
    {
      Finding f;
      f.severity = Finding::Error;
      f.code = "InvalidSpacing";
      f.message = "Slice " + std::to_string(s) + " has invalid pixel spacing.";
      findings.push_back(f);
    }
    if (!IsSupportedPixelFormat(slice.PixelFormat))
    {
      Finding f;
      f.severity = Finding::Error;
      f.code = "UnsupportedData";
      f.message = "Slice " + std::to_string(s) + " uses unsupported pixel format '"
        + slice.PixelFormat + "'.";
      findings.push_back(f);
    }
    else if (slice.PixelFormat.empty())
    {
      Finding f;
      f.severity = Finding::Warning;
      f.code = "UnknownPixelFormat";
      f.message = "Slice " + std::to_string(s) + " pixel format is unknown; verify before loading.";
      findings.push_back(f);
    }

    // Orientation consistency against the reference slice.
    double cosines[9];
    for (int i = 0; i < 3; ++i)
    {
      cosines[i] = slice.RowCosines[i];
      cosines[3 + i] = slice.ColumnCosines[i];
    }
    bool consistent = true;
    for (int i = 0; i < 9; ++i)
    {
      if (!std::isfinite(cosines[i]) || std::abs(cosines[i] - referenceCosines[i]) > 1e-4)
      {
        consistent = false;
        break;
      }
    }
    if (!consistent)
    {
      Finding f;
      f.severity = Finding::Error;
      f.code = "InconsistentDirection";
      f.message = "Slice " + std::to_string(s) + " orientation differs from the series reference.";
      findings.push_back(f);
    }

    if (slice.InstanceNumber >= 0)
    {
      instanceNumbers.insert(slice.InstanceNumber);
    }
  }

  // Missing-slice detection over the InstanceNumber range.
  if (!instanceNumbers.empty())
  {
    int minInstance = *instanceNumbers.begin();
    int maxInstance = *instanceNumbers.rbegin();
    std::vector<int> missing;
    for (int n = minInstance; n <= maxInstance; ++n)
    {
      if (instanceNumbers.find(n) == instanceNumbers.end())
      {
        missing.push_back(n);
      }
    }
    if (!missing.empty())
    {
      Finding f;
      f.severity = Finding::Warning;
      f.code = "MissingSlice";
      f.message = "Series has " + std::to_string(missing.size()) + " missing instance(s) between "
        + std::to_string(minInstance) + " and " + std::to_string(maxInstance) + ".";
      findings.push_back(f);
    }
  }
}

bool vtkSlicerDentalDICOMModuleLogic::IsSeriesLoadable(const std::vector<SliceInfo>& slices)
{
  std::vector<Finding> findings;
  this->ValidateSeries(slices, findings);
  for (const auto& f : findings)
  {
    if (f.severity == Finding::Error)
    {
      return false;
    }
  }
  return true;
}