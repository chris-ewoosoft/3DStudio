# 06 — Code Examples

Every example below uses **only APIs verified against the current headers**
(paths cited). Rendering-pipeline examples that require wiring TimStudio policy
classes to Slicer MRML renderers are marked **[PENDING WIRING]** because those
integrations do not exist yet in the codebase (see 11-known-limitations.md).

---

## 1. Coordinate conversion (create scene geometry in RAS)

```cpp
// Header: vtkDentalCoordinateService.h (DentalSupport)
#include "vtkDentalCoordinateService.h"
#include "vtkMatrix4x4.h"

vtkDentalCoordinateService* cs = vtkDentalCoordinateService::New();
double spacing[3]      = {0.4, 0.4, 0.4};        // mm voxel size
double origin[3]      = {-90.0, -120.0, -140.0}; // LPS origin (mm)
double dirCosines[9]  = {1,0,0, 0,1,0, 0,0,1};   // IJK->LPS row-major

double rasPoint[3];
bool ok = cs->VoxelToPhysical(/*ijk=*/voxel, spacing, origin, dirCosines,
                              /*outputSpace=*/1 /*RAS*/, rasPoint);

vtkMatrix4x4* ijkToRas = vtkMatrix4x4::New();
cs->VoxelToRasMatrix(spacing, origin, dirCosines, ijkToRas);
```

## 2. Load a surface mesh with unit confirmation

```cpp
// Header: vtkDentalScanReader.h (DentalIO)
#include "vtkDentalScanReader.h"

vtkDentalScanReader* reader = vtkDentalScanReader::New();
if (!reader->ReadWithConfirmation("scan.stl", "mm"))
{
  qCritical() << reader->GetLastErrorMessage();
}
const std::vector<double>& pts = reader->GetPoints();     // xyz triplets
const std::vector<int>& tris   = reader->GetTriangles();  // triangle indices
int axis = reader->GetDominantAxis();                     // 0/1/2 or -1
```

## 3. Create a mesh (points + triangles → VTK polydata)

TimStudio's mesh data model is plain vectors (Verified). Building renderable
geometry uses standard VTK (target APIs exist in pinned VTK):

```cpp
// TimStudio data model: vtkDentalScanReader.h / vtkDentalClearance.h
// VTK render path (standard VTK, Partial confidence):
#include "vtkPolyData.h"
#include "vtkPoints.h"
#include "vtkCellArray.h"

vtkPolyData* poly = vtkPolyData::New();
vtkPoints* points = vtkPoints::New();
for (size_t i = 0; i < pts.size(); i += 3)
  points->InsertNextPoint(pts[i], pts[i + 1], pts[i + 2]);

vtkCellArray* polys = vtkCellArray::New();
for (size_t i = 0; i < tris.size(); i += 3)
{
  polys->InsertNextCell(3);
  polys->InsertCellPoint(tris[i]);
  polys->InsertCellPoint(tris[i + 1]);
  polys->InsertCellPoint(tris[i + 2]);
}
poly->SetPoints(points);
poly->SetPolys(polys);
```

## 4. Clearance evaluation (implant vs nerve/bone)

```cpp
// Header: vtkDentalClearance.h (DentalGeometry)
#include "vtkDentalClearance.h"

vtkDentalClearance* clr = vtkDentalClearance::New();
double placement[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 10,20,-5,1}; // RAS 4x4
clr->SetImplantSurface(implantPointsLocal, placement);
clr->SetReferenceSurface(nerveWorldPoints, nerveTriangles); // triangles optional

vtkDentalClearance::Result r = clr->EvaluateClearance();
if (r.Status == vtkDentalClearance::Ok)
{
  qDebug() << "min clearance mm:" << r.MinClearanceMM << "intersects:" << r.Intersects;
}
// Never treat InsufficientData/InvalidInput as "safe".
```

## 5. Registration with undo

```cpp
// Header: vtkDentalScanRegistration.h (DentalRegistration)
#include "vtkDentalScanRegistration.h"

vtkDentalScanRegistration* reg = vtkDentalScanRegistration::New();
reg->SetMovingPoints(scanPointsRAS);
reg->SetFixedPoints(referencePointsRAS);
reg->AddLandmarkPair(movingLm, fixedLm);          // >= 3 pairs required
reg->AddIndependentFiducial(movingFid, fixedFid); // error measurement only

double transform[16];
if (reg->Register(transform))
  qDebug() << "RMS err (mm):" << reg->GetIndependentErrorMM();
else
  reg->Undo(); // restore pre-registration transform
```

## 6. Curved-planar reconstruction (panorama)

```cpp
// Headers: vtkDentalArchSampler.h + vtkDentalCPRReconstructor.h (DentalCPR)
#include "vtkDentalArchSampler.h"
#include "vtkDentalCPRReconstructor.h"
#include "vtkImageData.h"

vtkDentalArchSampler* sampler = vtkDentalArchSampler::New();
sampler->SetControlPoints(archControlPointsXYZ); // world mm
std::string err;
if (!sampler->ValidateArch(err)) { /* handle */ }

vtkDentalCPRReconstructor* cpr = vtkDentalCPRReconstructor::New();
cpr->SetInputVolume(volumeImageData);            // physical space
cpr->SetArchSampler(sampler);
cpr->SetSampleStepMm(1.0);
cpr->SetSlabThicknessMm(20.0);
cpr->SetProjectionMode(vtkDentalCPRReconstructor::PROJECTION_MAX);

vtkImageData* pano = vtkImageData::New();
if (cpr->Reconstruct(pano)) { /* display pano */ }
```

## 7. Panoramic pixel → ray (no unique 3D point without depth)

```cpp
// Header: vtkSlicerDentalPanoramaModuleLogic.h (DentalPanorama)
#include "vtkSlicerDentalPanoramaModuleLogic.h"

vtkSlicerDentalPanoramaModuleLogic* panoLogic = vtkSlicerDentalPanoramaModuleLogic::New();
panoLogic->SetArchSampler(sampler);
panoLogic->SetArchIndex(42);

double origin[3], direction[3];
bool complete = false;
panoLogic->PixelToRay(/*column=*/100, /*row=*/128, /*rowSpacingMm=*/0.1,
                      origin, direction, complete);
if (!complete)
  { /* depth not chosen: origin is NOT a unique 3D point */ }
```

## 8. Implant placement + persistence

```cpp
// Headers: vtkSlicerDentalImplantPlacementController.h (DentalImplant)
#include "vtkSlicerDentalImplantPlacementController.h"

auto* ctrl = vtkSlicerDentalImplantPlacementController::New();
ctrl->SetCatalog(catalog); // validated entries
vtkSlicerDentalImplantPlacementController::Placement p;
p.ImplantCode = "DX-3.75-10";
p.PositionRAS[0] = 12.0; p.PositionRAS[1] = -30.0; p.PositionRAS[2] = 5.0;
p.RotationZDeg = 15.0;
p.Label = "Tooth 16";
if (!ctrl->SetPlacement(p)) { /* code not in catalog */ }

double matrix[16];
ctrl->GetPlacementTransform("DX-3.75-10", matrix); // shared by MPR/CPR/3D
ctrl->Save("placements.json");                      // atomic write
ctrl->Undo();                                      // bounded undo stack
```

## 9. Case manifest persistence

```cpp
// Header: vtkDentalCaseStore.h (DentalIO)
#include "vtkDentalCaseStore.h"

vtkDentalCaseStore* store = vtkDentalCaseStore::New();
store->SetCaseDirectory("C:/Cases");
double t[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
store->SaveManifest("CASE-001", "D:/dicom/CASE-001", "mm", t, "first scan");

std::string dicomPath, units, notes;
int version = 0;
if (store->LoadManifest("CASE-001", dicomPath, units, t, notes, version))
  qDebug() << "manifest v" << version << units;
```

## 10. Nerve pathway editing + atomic save/load

```cpp
// Header: vtkSlicerDentalNerveModuleLogic.h (DentalNerve)
#include "vtkSlicerDentalNerveModuleLogic.h"

vtkSlicerDentalNerveModuleLogic* nerve = vtkSlicerDentalNerveModuleLogic::New();
nerve->BeginPathway();
vtkSlicerDentalNerveModuleLogic::PathPoint pt;
pt.PositionRAS[0] = 5.0; pt.PositionRAS[1] = -20.0; pt.PositionRAS[2] = 0.0;
pt.RadiusMM = 1.2;
nerve->AppendPoint(pt);
nerve->Save("nerve.json");   // atomic tmp->verify->rename
```

## 11. Measurements on RAS points

```cpp
// Header: vtkSlicerDentalMeasurementModuleLogic.h (DentalMeasurement)
#include "vtkSlicerDentalMeasurementModuleLogic.h"

vtkSlicerDentalMeasurementModuleLogic* m = vtkSlicerDentalMeasurementModuleLogic::New();
double len = m->PolylineLengthMM(pointsRAS);   // -1.0 on invalid
double ang = m->AngleAtVertexDeg(a, b, c);     // [0,180] deg
double area = m->PolygonAreaMM2(coplanarRAS);  // Newell method, mm^2
```

## 12. MRML scene node (viewer state persistence) — **[VERIFIED PATTERN]**

```cpp
// Headers: vtkMRMLDentalViewerNode.h / vtkMRMLDentalViewerDisplayNode.h
#include "vtkMRMLDentalViewerNode.h"
#include "vtkMRMLDentalViewerDisplayNode.h"
#include "vtkMRMLScene.h"

vtkMRMLScene* scene = /* from qSlicerApplication */;
scene->StartStateTransaction();

vtkMRMLDentalViewerNode* node = vtkMRMLDentalViewerNode::SafeDownCast(
  scene->AddNewNodeByClass("vtkMRMLDentalViewerNode"));
node->SetShowArchCenterline(true);
node->SetWindowLevel(300.0);
node->SetWindowWidth(1500.0);

vtkMRMLDentalViewerDisplayNode* dn = vtkMRMLDentalViewerDisplayNode::SafeDownCast(
  scene->AddNewNodeByClass("vtkMRMLDentalViewerDisplayNode"));
dn->SetShowArchOverlay(true);
dn->SetOverlayOpacity(0.65); // clamped to [0,1] internally

scene->EndStateTransaction();
```

## 13. Mouse interaction / picking — **[NO VERIFIED CODE IN REPO]**

TimStudio contains **no picker or interactor-event code** (Verified by
exhaustive scan). The Open Inventor `SoRayPickAction` / `SoEventCallback`
workflow must be implemented on the Slicer/VTK stack, e.g.:

```cpp
// Target APIs (standard VTK/Slicer — Partial confidence, not used in repo):
// vtkCellPicker picker; picker.SetTolerance(0.005);
// picker.Pick(x, y, 0.0, renderer);  // then actor/pickposition
```

Do **not** assume a TimStudio wrapper exists — none does.

## 14. Clipping — **[PENDING WIRING]**

```cpp
// Policy layer exists (Verified):
#include "vtkDentalVolumeController.h"
vtkDentalVolumeController* vc = vtkDentalVolumeController::New();
int idx = vc->AddClippingPlane(originRAS, normalUnit); // -1 on failure
vc->ApplyPreset("Bone"); // W=1500 L=300 (verified constants)
// Renderer wiring to vtkMRMLVolumeRenderingDisplayNode is NOT implemented (T013).
```

## 15. Resource cleanup

```cpp
// VTK ref-counting: every New() needs one Register/Delete pair or a smart pointer.
vtkNew<vtkDentalCoordinateService> cs;          // automatic (vtkNew)
vtkSmartPointer<vtkPolyData> poly = vtkPolyData::New();
```

See [07-memory-lifecycle.md](07-memory-lifecycle.md) for the full lifecycle rules.