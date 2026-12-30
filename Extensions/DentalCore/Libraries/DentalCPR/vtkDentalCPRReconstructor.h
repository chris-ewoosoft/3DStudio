/**
 * @class   vtkDentalCPRReconstructor
 * @brief   Curved-planar-reformatting reconstructor (T016, plan 4.1).
 *
 * Resamples a 3D volume along a dental arch (from vtkDentalArchSampler):
 * at each arch sample it extracts a slab and the orthogonal cross-sections,
 * producing a 2D panoramic-style image (width = arch position, height =
 * slab thickness / projection direction).
 *
 * Supports adjustable step, slab thickness and projection mode
 * (max-intensity, mean, min). Works on any vtkImageData volume in physical
 * (LPS/RAS) space using an IJK transform.
 */

#ifndef vtkDentalCPRReconstructor_h
#define vtkDentalCPRReconstructor_h

#include <vtkObject.h>
#include <vtkIndent.h>

#include <vector>

#include "vtkDentalCPRExport.h"

#include <vtkImageData.h>

#include <vtkDentalArchSampler.h>

class VTK_DENTALCPR_EXPORT vtkDentalCPRReconstructor : public vtkObject
{
public:
  /// Projection modes for collapsing the slab into one pixel per column.
  enum ProjectionMode
  {
    PROJECTION_MAX = 0, ///< max intensity projection (default)
    PROJECTION_MEAN = 1,
    PROJECTION_MIN = 2
  };

  static vtkDentalCPRReconstructor* New();
  vtkTypeMacro(vtkDentalCPRReconstructor, vtkObject);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  /// Set the input volume (physical space; needs IJKToRAS direction).
  vtkSetObjectMacro(InputVolume, vtkImageData);
  vtkGetObjectMacro(InputVolume, vtkImageData);

  /// Set the arch sampler providing the curve and frames.
  vtkSetObjectMacro(ArchSampler, vtkDentalArchSampler);
  vtkGetObjectMacro(ArchSampler, vtkDentalArchSampler);

  /// Step between arch samples in mm (default 1.0).
  vtkSetMacro(SampleStepMm, double);
  vtkGetMacro(SampleStepMm, double);

  /// Full slab thickness in mm along the binormal (default 20.0).
  vtkSetMacro(SlabThicknessMm, double);
  vtkGetMacro(SlabThicknessMm, double);

  /// Height of the output image in voxels along the slab normal direction
  /// (default 256).
  vtkSetMacro(OutputHeight, int);
  vtkGetMacro(OutputHeight, int);

  /// Voxel spacing of the output image (default 1x1 mm).
  vtkSetVector2Macro(OutputSpacingMm, double);
  vtkGetVector2Macro(OutputSpacingMm, double);

  /// Projection mode.
  vtkSetMacro(ProjectionMode, int);
  vtkGetMacro(ProjectionMode, int);

  /// Run the reconstruction. Output is a 2D vtkImageData (grayscale) whose
  /// width corresponds to arch position and height to slab extent.
  /// Returns true on success; on failure GetLastErrorMessage explains why.
  bool Reconstruct(vtkImageData* output);

  const std::string& GetLastErrorMessage() const { return this->LastErrorMessage; }

protected:
  vtkDentalCPRReconstructor();
  ~vtkDentalCPRReconstructor() override;

  vtkImageData* InputVolume;
  vtkDentalArchSampler* ArchSampler;
  double SampleStepMm;
  double SlabThicknessMm;
  int OutputHeight;
  double OutputSpacingMm[2];
  int ProjectionMode;
  std::string LastErrorMessage;

  // Sample one column of the output at arch index k.
  bool ReconstructColumn(vtkImageData* volume,
    const double position[3], const double normal[3], const double binormal[3],
    double thicknessMm, int height, double spacing[2],
    int mode, double column[/*height*/]);

private:
  vtkDentalCPRReconstructor(const vtkDentalCPRReconstructor&) = delete;
  void operator=(const vtkDentalCPRReconstructor&) = delete;
};

#endif