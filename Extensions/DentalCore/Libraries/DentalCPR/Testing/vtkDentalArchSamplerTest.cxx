#include "vtkDentalArchSampler.h"

#include <vtkPoints.h>

#include <cmath>
#include <vector>

namespace
{
int Failures = 0;

void Check(bool condition, const char* what)
{
  if (!condition)
  {
    std::cerr << "FAIL: " << what << "\n";
    ++Failures;
  }
}
}

int vtkDentalArchSamplerTest(int, char*[])
{
  // --- Degenerate input handling -------------------------------------------------
  {
    vtkDentalArchSampler* s = vtkDentalArchSampler::New();
    std::vector<double> tooFew = { 0, 0, 0, 1, 0, 0 };
    s->SetControlPoints(tooFew);
    std::string err;
    Check(!s->ValidateArch(err), "fewer than 4 points rejected");
    s->Delete();
  }
  {
    vtkDentalArchSampler* s = vtkDentalArchSampler::New();
    std::vector<double> dup = { 0, 0, 0, 0, 0, 0, 1, 0, 0, 2, 0, 0 };
    s->SetControlPoints(dup);
    std::string err;
    Check(!s->ValidateArch(err), "duplicate points rejected");
    s->Delete();
  }

  // --- Straight arch: constant frame -------------------------------------------
  {
    vtkDentalArchSampler* s = vtkDentalArchSampler::New();
    std::vector<double> straight = {
      0, 0, 0,
      10, 0, 0,
      20, 0, 0,
      30, 0, 0,
      40, 0, 0
    };
    s->SetControlPoints(straight);
    std::string err;
    Check(s->ValidateArch(err), "straight arch valid");
    Check(std::fabs(s->GetArchLength() - 40.0) < 0.5, "arch length ~40mm");

    std::vector<double> pos, tan, nrm, bin;
    const int count = s->SampleArch(2.0, 10.0, pos, tan, nrm, bin);
    Check(count > 0, "sampling produced results");
    // Tangent should be +X everywhere on a straight arch.
    bool tangentOk = true;
    for (int k = 0; k < count; ++k)
    {
      if (std::fabs(tan[static_cast<size_t>(k) * 3] - 1.0) > 1e-3)
      {
        tangentOk = false;
      }
    }
    Check(tangentOk, "tangent is +X on straight arch");
    // Frames must be unit length.
    bool unitOk = true;
    for (int k = 0; k < count; ++k)
    {
      const double nl = std::sqrt(
        nrm[static_cast<size_t>(k) * 3] * nrm[static_cast<size_t>(k) * 3] +
        nrm[static_cast<size_t>(k) * 3 + 1] * nrm[static_cast<size_t>(k) * 3 + 1] +
        nrm[static_cast<size_t>(k) * 3 + 2] * nrm[static_cast<size_t>(k) * 3 + 2]);
      if (std::fabs(nl - 1.0) > 1e-6) { unitOk = false; }
    }
    Check(unitOk, "normals are unit length");
    s->Delete();
  }

  // --- Curved arch (semicircle-ish): continuity of the frame -------------------
  {
    vtkDentalArchSampler* s = vtkDentalArchSampler::New();
    vtkPoints* pts = vtkPoints::New();
    const int n = 9;
    for (int i = 0; i < n; ++i)
    {
      const double a = M_PI * static_cast<double>(i) / (n - 1);
      pts->InsertNextPoint(10.0 * std::cos(a), 10.0 * std::sin(a), 0.0);
    }
    Check(s->SetControlPoints(pts), "curved arch accepted");
    pts->Delete();

    std::vector<double> pos, tan, nrm, bin;
    const int count = s->SampleArch(1.0, 5.0, pos, tan, nrm, bin);
    Check(count > 10, "curved arch sampled");
    // Consecutive tangents should change smoothly (no flips): dot > 0.
    bool smooth = true;
    for (int k = 1; k < count; ++k)
    {
      const double dot =
        tan[static_cast<size_t>(k) * 3] * tan[static_cast<size_t>(k - 1) * 3] +
        tan[static_cast<size_t>(k) * 3 + 1] * tan[static_cast<size_t>(k - 1) * 3 + 1] +
        tan[static_cast<size_t>(k) * 3 + 2] * tan[static_cast<size_t>(k - 1) * 3 + 2];
      if (dot < 0.9) { smooth = false; }
    }
    Check(smooth, "tangent frame continuous along curve");
    s->Delete();
  }

  if (Failures == 0)
  {
    std::cout << "vtkDentalArchSamplerTest: ALL PASSED\n";
    return EXIT_SUCCESS;
  }
  std::cout << "vtkDentalArchSamplerTest: " << Failures << " FAILURE(S)\n";
  return EXIT_FAILURE;
}