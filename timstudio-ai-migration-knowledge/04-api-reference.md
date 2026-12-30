# 04 — API Reference

All signatures below were read directly from the public headers listed for each
class. No API is invented. Where behavior is documented only in header comments
without runtime verification, it is noted.

Legend: **[S]** = skeleton (state/policy only, not wired to renderers).

---

## 1. DentalSupport library

Export macro: `VTK_DENTAL_SUPPORT_EXPORT`

### 1.1 `vtkDentalCoordinateService` : `vtkObject`
Header: `Extensions/DentalCore/Libraries/DentalSupport/vtkDentalCoordinateService.h`
Purpose: IJK ↔ LPS ↔ RAS conversions, direction-cosine validation.
Thread-safety: none documented; assume main-thread only.

| Method | Signature | Notes |
|---|---|---|
| `New` | `static vtkDentalCoordinateService* New()` | VTK factory |
| `VoxelToPhysical` | `bool VoxelToPhysical(const double ijk[3], const double spacing[3], const double origin[3], const double directionCosines[9], int outputSpace, double output[3])` | `outputSpace`: 0=LPS, 1=RAS. Returns false on degenerate direction |
| `PhysicalToVoxel` | `bool PhysicalToVoxel(const double xyz[3], const double spacing[3], const double origin[3], const double directionCosines[9], int outputSpace, int ijk[3])` | Inverse; floor to integer voxel |
| `VoxelToRasMatrix` | `bool VoxelToRasMatrix(const double spacing[3], const double origin[3], const double directionCosines[9], vtkMatrix4x4* matrix)` | Equivalent to Slicer IJKToRASMatrix |
| `LpsToRasDirectionCosines` | `void LpsToRasDirectionCosines(const double lps[9], double ras[9])` | RAS = diag(-1,-1,1)·LPS |
| `IsOrthonormal` | `bool IsOrthonormal(const double directionCosines[9], double tolerance = 1e-4)` | Default tolerance 1e-4 |
| `AreConsistent` | `bool AreConsistent(const double a[9], const double b[9], double tolerance = 1e-4)` | Same slice frame check |
| `IsValidSpacing` | `bool IsValidSpacing(const double spacing[3])` | Finite, strictly positive |

### 1.2 `vtkDentalAtomicFileWriter` : `vtkObject`
Header: `.../DentalSupport/vtkDentalAtomicFileWriter.h`
Purpose: crash-safe writes (tmp → verify → rename). Never throws.

| Method | Signature | Notes |
|---|---|---|
| `WriteAtomic` | `bool WriteAtomic(const std::string& path, const std::vector<char>& bytes)` | Raw bytes |
| `WriteAtomicText` | `bool WriteAtomicText(const std::string& path, const std::string& text)` | UTF-8 text |
| `GetLastErrorMessage` | `const std::string& GetLastErrorMessage() const` | Empty on success |

### 1.3 `vtkDentalJsonFileIO` : `vtkObject`
Header: `.../DentalSupport/vtkDentalJsonFileIO.h`

| Method | Signature |
|---|---|
| `SaveAtomic` | `bool SaveAtomic(const std::string& path, const std::string& jsonText)` |
| `LoadText` | `bool LoadText(const std::string& path, std::string& outText)` |

### 1.4 `vtkDentalJsonFields.h` (header-only namespace, no class)
Header: `.../DentalSupport/vtkDentalJsonFields.h`
Scope: **flat JSON objects only** (one level of arrays). Not a general parser —
use vtkJson for arbitrary JSON. Never throws.

| Function | Signature |
|---|---|
| `ExtractStringField` | `inline bool ExtractStringField(const std::string& json, const std::string& key, std::string& value)` |
| `ExtractNumberField` | `inline bool ExtractNumberField(const std::string& json, const std::string& key, double& value)` |
| `ExtractIntField` | `inline bool ExtractIntField(const std::string& json, const std::string& key, int& value)` |
| `ExtractDoubleArray` | `inline bool ExtractDoubleArray(const std::string& json, const std::string& key, std::vector<double>& values)` |

---

## 2. DentalIO library

Export macro: `VTK_DENTALIO_EXPORT`

### 2.1 `vtkDentalScanReader` : `vtkObject`
Header: `.../DentalIO/vtkDentalScanReader.h`
Purpose: STL/PLY/OBJ surface reader with mandatory unit confirmation.

| Method | Signature | Notes |
|---|---|---|
| `Read` | `bool Read(const std::string& path)` | Fails without embedded unit metadata unless confirmed |
| `ReadWithConfirmation` | `bool ReadWithConfirmation(const std::string& path, const std::string& confirmedUnits)` | `"mm"` or `"m"` |
| `GetUnitsConfirmed` | `bool GetUnitsConfirmed() const` | |
| `GetUnits` | `const std::string& GetUnits() const` | |
| `GetPoints` | `const std::vector<double>& GetPoints() const` | xyz triplets, de-indexed triangle order for indexed formats |
| `GetTriangles` | `const std::vector<int>& GetTriangles() const` | Empty for point clouds |
| `GetDominantAxis` | `int GetDominantAxis() const` | 0=X, 1=Y, 2=Z, -1 unknown |
| `GetLastErrorMessage` | `const std::string& GetLastErrorMessage() const` | |

### 2.2 `vtkDentalCaseStore` : `vtkObject`
Header: `.../DentalIO/vtkDentalCaseStore.h`
Manifest JSON fields: `formatVersion`, `caseId`, `dicomSourcePath`, `units`,
`transformMatrix` (RAS, 16 doubles row-major), `createdAtUtc`, `notes`.
`static const int CurrentFormatVersion = 1;`

| Method | Signature |
|---|---|
| `CaseDirectory` | `vtkSetStringMacro / vtkGetStringMacro` |
| `SaveManifest` | `bool SaveManifest(const std::string& caseId, const std::string& dicomSourcePath, const std::string& units, const double transformRAS[16], const std::string& notes)` |
| `LoadManifest` | `bool LoadManifest(const std::string& caseId, std::string& dicomSourcePath, std::string& units, double transformRAS[16], std::string& notes, int& formatVersion)` |
| `ListCases` | `std::vector<std::string> ListCases() const` |
| `CaseExists` | `bool CaseExists(const std::string& caseId) const` |
| `GetLastErrorMessage` | `const std::string& GetLastErrorMessage() const` |

---

## 3. DentalCPR library

Export macro: `VTK_DENTALCPR_EXPORT`

### 3.1 `vtkDentalArchSampler` : `vtkObject`
Header: `.../DentalCPR/vtkDentalArchSampler.h`
Catmull-Rom spline over control points; arc-length table built once so
`ArcLengthAt()` is O(1). Default `SampleResolution = 500`.

| Method | Signature | Notes |
|---|---|---|
| `SetControlPoints` | `bool SetControlPoints(vtkPoints* controlPoints)` / `void SetControlPoints(const std::vector<double>& pointsXYZ)` | world mm |
| `SampleResolution` | `vtkSetMacro/vtkGetMacro(int)` | default 500 |
| `GetArchLength` | `double GetArchLength() const` | mm |
| `ValidateArch` | `bool ValidateArch(std::string& errorString)` | |
| `SampleArch` | `int SampleArch(double stepMm, double thicknessMm, std::vector<double>& positions, std::vector<double>& tangents, std::vector<double>& normals, std::vector<double>& binormals)` | Returns sample count; 0 on failure |

### 3.2 `vtkDentalCPRReconstructor` : `vtkObject`
Header: `.../DentalCPR/vtkDentalCPRReconstructor.h`
`enum ProjectionMode { PROJECTION_MAX = 0, PROJECTION_MEAN = 1, PROJECTION_MIN = 2 }`

| Method | Signature | Defaults |
|---|---|---|
| `SetInputVolume` | `void SetInputVolume(vtkImageData*)` + `vtkGetObjectMacro(InputVolume, vtkImageData)` | |
| `SetArchSampler` | `void SetArchSampler(vtkDentalArchSampler*)` + `vtkGetObjectMacro` | |
| `SampleStepMm` | `vtkSetMacro/vtkGetMacro(double)` | 1.0 |
| `SlabThicknessMm` | `vtkSetMacro/vtkGetMacro(double)` | 20.0 |
| `OutputHeight` | `vtkSetMacro/vtkGetMacro(int)` | 256 |
| `OutputSpacingMm` | `vtkSetVector2Macro/vtkGetVector2Macro(double)` | 1×1 mm |
| `ProjectionMode` | `vtkSetMacro/vtkGetMacro(int)` | MAX |
| `Reconstruct` | `bool Reconstruct(vtkImageData* output)` | Output 2D grayscale |

---

## 4. DentalGeometry library

Export macro: `VTK_DENTALGEOMETRY_EXPORT`

### 4.1 `vtkDentalClearance` : `vtkObject`
Header: `.../DentalGeometry/vtkDentalClearance.h`
`enum Status { Ok = 0, InsufficientData, InvalidInput }`
`struct Result { Status Status; double MinClearanceMM; bool Intersects; std::string Message; }`
Design rule: never concludes "safe" on incomplete data; caller must check `Status`.

| Method | Signature |
|---|---|
| `SetImplantSurface` | `void SetImplantSurface(const std::vector<double>& pointsLocal, const double placement[16])` |
| `SetReferenceSurface` | `void SetReferenceSurface(const std::vector<double>& worldPoints, const std::vector<int>& triangleIndices)` |
| `EvaluateClearance` | `Result EvaluateClearance() const` |
| `PointToSegmentDistanceMM` | `static double PointToSegmentDistanceMM(const double point[3], const double a[3], const double b[3])` |
| `MinPointSetDistanceMM` | `static double MinPointSetDistanceMM(const std::vector<double>& a, const std::vector<double>& b)` |
| `SegmentsIntersect` | `static bool SegmentsIntersect(const double a0[3], const double a1[3], const double b0[3], const double b1[3], double toleranceMM)` |

---

## 5. DentalRegistration library

Export macro: `VTK_DENTALREGISTRATION_EXPORT`

### 5.1 `vtkDentalScanRegistration` : `vtkObject`
Header: `.../DentalRegistration/vtkDentalScanRegistration.h`
Landmark alignment (centroid + Kabsch, ≥3 pairs) then ICP refinement.
Original transform always retained; error measured on independent fiducials.

| Method | Signature |
|---|---|
| `SetMovingPoints` / `SetFixedPoints` | `void SetMovingPoints(const std::vector<double>& points)` (RAS mm) |
| `AddLandmarkPair` | `void AddLandmarkPair(const double moving[3], const double fixed[3])` |
| `AddIndependentFiducial` | `void AddIndependentFiducial(const double moving[3], const double fixed[3])` |
| `Register` | `bool Register(double resultingTransform[16])` |
| `GetOriginalTransform` | `const double* GetOriginalTransform() const` |
| `GetIndependentErrorMM` | `double GetIndependentErrorMM() const` (−1.0 before Register) |
| `Undo` | `void Undo()` |

---

## 6. DentalRendering library

Export macro: `VTK_DENTALRENDERING_EXPORT`

### 6.1 `vtkDentalVolumeController` : `vtkObject` **[S]**
Header: `.../DentalRendering/vtkDentalVolumeController.h`
`enum QualityMode { Interactive = 0, Static = 1 }`,
`enum Preset { Bone = 0, Tooth = 1, Custom = 2 }`.
Preset W/L (verified from implementation): Bone W=1500/L=300, Tooth W=2500/L=600.
**Skeleton**: stores policy only; not yet wired to
`vtkMRMLVolumeRenderingDisplayNode` / `vtkMRMLVolumeProperty`.

| Method | Signature |
|---|---|
| `ApplyPreset` | `bool ApplyPreset(const std::string& presetName)` |
| `GetPresetName` | `std::string GetPresetName() const` |
| `SetRoiBounds` / `GetRoiBounds` / `ClearRoi` | `bool SetRoiBounds(const double bounds[6])`; `bool GetRoiBounds(double bounds[6]) const`; `void ClearRoi()` |
| `AddClippingPlane` | `int AddClippingPlane(const double origin[3], const double normal[3])` (index, −1 failure) |
| `ClearClippingPlanes` / `GetClippingPlaneCount` | `void` / `int ... const` |
| `SetQualityMode` / `GetQualityMode` | `void SetQualityMode(QualityMode)` / `QualityMode ... const` |
| `EstimateVolumeVramMib` | `double EstimateVolumeVramMib(int dimensions[3], double bytesPerVoxel) const` |
| `FitsInVramBudget` | `bool FitsInVramBudget(int dimensions[3], double bytesPerVoxel, double budgetMib) const` |

---

## 7. Loadable module logic classes

### 7.1 `vtkSlicerDentalViewerModuleLogic` : `vtkObject` **[S]**
Header: `.../DentalViewer/Logic/vtkSlicerDentalViewerModuleLogic.h`
Export: `VTK_SLICER_DENTALVIEWER_MODULE_LOGIC_EXPORT`
`enum SliceAxis { Axial = 0, Coronal = 1, Sagittal = 2 }`
Defaults: Window=1500, Level=300, Zoom=1.0, SlabNormal=(0,0,1).

| Method | Signature |
|---|---|
| `SetCrosshairPosition` | `virtual bool SetCrosshairPosition(double x, double y, double z)` (RAS mm) |
| `GetCrosshairPosition` | `void GetCrosshairPosition(double position[3])` |
| `SetSliceOffset` | `virtual bool SetSliceOffset(SliceAxis axis, int offset)` |
| `GetSliceOffset` | `int GetSliceOffset(SliceAxis axis)` (−1 invalid) |
| `SetWindowLevel` | `virtual bool SetWindowLevel(double window, double level)` |
| `GetWindowLevel` | `void GetWindowLevel(double& window, double& level)` |
| `SetSlab` | `virtual bool SetSlab(bool enabled, const double normal[3], const double center[3])` |
| `GetSlabState` | `bool GetSlabState(bool& enabled, double normal[3], double center[3])` |
| `SetZoom` | `virtual bool SetZoom(double factor)` |
| `IsOffsetInRange` | `bool IsOffsetInRange(SliceAxis axis, int offset, int extent) const` |

### 7.2 `vtkSlicerDentalDICOMModuleLogic` : `vtkObject` **[S]**
Header: `.../DentalDICOM/Logic/vtkSlicerDentalDICOMModuleLogic.h`
`struct SliceInfo { std::string InstanceUID; int InstanceNumber; double RowCosines[3]; double ColumnCosines[3]; double PixelSpacing[2]; int ColumnsDim, RowsDim; std::string PixelFormat; }`
`struct Finding { enum Severity { Info, Warning, Error }; Severity severity; std::string code; std::string message; }`
Finding codes (documented): `MissingSlice`, `InconsistentDirection`, `UnsupportedData`.

| Method | Signature |
|---|---|
| `ValidateSeries` | `void ValidateSeries(const std::vector<SliceInfo>& slices, std::vector<Finding>& findings)` |
| `IsSeriesLoadable` | `bool IsSeriesLoadable(const std::vector<SliceInfo>& slices)` |

### 7.3 `vtkSlicerDentalMeasurementModuleLogic` : `vtkObject`
Header: `.../DentalMeasurement/Logic/vtkSlicerDentalMeasurementModuleLogic.h`
All methods return `-1.0` on invalid input and set `GetLastErrorMessage()`.

| Method | Signature |
|---|---|
| `PolylineLengthMM` | `double PolylineLengthMM(const std::vector<double>& pointsRAS) const` |
| `AngleAtVertexDeg` | `double AngleAtVertexDeg(const double a[3], const double b[3], const double c[3]) const` |
| `PolygonAreaMM2` | `double PolygonAreaMM2(const std::vector<double>& pointsRAS) const` (Newell method) |
| `PointToSegmentDistanceMM` | `double PointToSegmentDistanceMM(const double p[3], const double a[3], const double b[3]) const` |

### 7.4 `vtkSlicerDentalSegmentationModuleLogic` : `vtkObject` **[S]**
Header: `.../DentalSegmentation/Logic/vtkSlicerDentalSegmentationModuleLogic.h`

| Method | Signature |
|---|---|
| `ThresholdSegment` | `bool ThresholdSegment(const std::vector<double>& volume, const int dims[3], double lower, double upper, std::vector<unsigned char>& labelMap)` |
| `EditRegionSphere` | `void EditRegionSphere(std::vector<unsigned char>& labelMap, const int dims[3], const int centerIJK[3], int radiusVoxels, unsigned char label, bool erase)` |
| `ExtractSurface` | `bool ExtractSurface(const std::vector<unsigned char>& labelMap, const int dims[3], const double spacing[3], const double originRAS[3], unsigned char label, std::vector<double>& pointsWorld, std::vector<int>& triangles)` |
| `SaveMask` | `bool SaveMask(const std::vector<unsigned char>& labelMap, const int dims[3], const double spacing[3], const double originRAS[3], const double ijkToRAS[16], const std::string& path) const` |
| `LoadMask` | `bool LoadMask(const std::string& path, std::vector<unsigned char>& labelMap, int dims[3], double spacing[3], double originRAS[3], double ijkToRAS[16]) const` (rejects geometry mismatch) |

### 7.5 `vtkSlicerDentalNerveModuleLogic` : `vtkObject` **[S]**
Header: `.../DentalNerve/Logic/vtkSlicerDentalNerveModuleLogic.h`
`struct PathPoint { double PositionRAS[3]; double RadiusMM; }`

| Method | Signature |
|---|---|
| `BeginPathway` | `void BeginPathway()` |
| `AppendPoint` | `bool AppendPoint(const PathPoint& point)` |
| `UpdatePoint` | `bool UpdatePoint(size_t index, const PathPoint& point)` |
| `RemovePoint` | `bool RemovePoint(size_t index)` |
| `GetPathway` | `const std::vector<PathPoint>& GetPathway() const` |
| `GetPathwayLengthMM` | `double GetPathwayLengthMM() const` |
| `ProjectToPlane` | `void ProjectToPlane(const double planePointRAS[3], const double normal[3], double toleranceMM, std::vector<std::pair<double,double>>& uv) const` |
| `Save` / `Load` | `bool Save(const std::string& path) const` / `bool Load(const std::string& path)` (atomic JSON) |

### 7.6 `vtkSlicerDentalImplantModuleLogic` : `vtkObject`
Header: `.../DentalImplant/Logic/vtkSlicerDentalImplantModuleLogic.h`
Export: `VTK_SLICER_DENTALIMPLANT_MODULE_LOGIC_EXPORT`
`struct ImplantEntry { std::string Code; double DiameterMM; double LengthMM; double AxisX, AxisY, AxisZ; std::string Units; int MeshVersion; }`

| Method | Signature |
|---|---|
| `ValidateEntry` | `bool ValidateEntry(const ImplantEntry& entry) const` |
| `ValidateCatalog` | `bool ValidateCatalog(const std::vector<ImplantEntry>& catalog) const` |
| `BuildPlacementTransform` | `void BuildPlacementTransform(const double positionRAS[3], double rotationZDeg, double matrix[16])` (implant axis +Z local) |
| `WorldToImplantLocal` | `void WorldToImplantLocal(const double worldRAS[3], const double placement[16], double local[3])` |

### 7.7 `vtkSlicerDentalImplantPlacementController` : `vtkObject`
Header: `.../DentalImplant/Logic/vtkSlicerDentalImplantPlacementController.h`
`struct Placement { std::string ImplantCode; double PositionRAS[3]; double RotationZDeg; std::string Label; }`
Bounded undo stack; single standard transform per implant shared across MPR/CPR/3D.

| Method | Signature |
|---|---|
| `SetCatalog` | `void SetCatalog(const std::vector<vtkSlicerDentalImplantModuleLogic::ImplantEntry>& catalog)` |
| `SetPlacement` | `bool SetPlacement(const Placement& placement)` (validates against catalog) |
| `GetPlacementTransform` | `bool GetPlacementTransform(const std::string& implantCode, double matrix[16]) const` |
| `GetPlacements` | `const std::vector<Placement>& GetPlacements() const` |
| `RemovePlacement` | `bool RemovePlacement(const std::string& implantCode)` |
| `Undo` | `bool Undo()` (false when history empty) |
| `Save` / `Load` | `bool Save(const std::string& path) const` / `bool Load(const std::string& path)` |

### 7.8 `vtkSlicerDentalImplantPlanningReport` : `vtkObject`
Header: `.../DentalImplant/Logic/vtkSlicerDentalImplantPlanningReport.h`
`struct ImplantReportEntry { std::string ImplantCode, Label; double ClearanceMM; bool BoneEvaluated, NerveEvaluated, Intersects; std::string Notes; }`
Never states "safe" for unevaluated items (`ClearanceMM = -1` when not evaluated).

| Method | Signature |
|---|---|
| `SetPlacements` | `void SetPlacements(const std::vector<vtkSlicerDentalImplantPlacementController::Placement>&)` |
| `SetClearanceResults` | `void SetClearanceResults(const std::vector<ImplantReportEntry>&)` |
| `Render` | `std::string Render() const` (UTF-8 plain text) |
| `WriteToFile` | `bool WriteToFile(const std::string& path) const` |

### 7.9 `vtkSlicerDentalPanoramaModuleLogic` : `vtkObject`
Header: `.../DentalPanorama/Logic/vtkSlicerDentalPanoramaModuleLogic.h`
Export: `VTK_SLICER_DENTALPANORAMA_MODULE_LOGIC_EXPORT`

| Method | Signature |
|---|---|
| `SetArchSampler` | `void SetArchSampler(vtkDentalArchSampler*)` + `vtkGetObjectMacro(ArchSampler, vtkDentalArchSampler)` |
| `ArchIndex` | `vtkSetMacro/vtkGetMacro(int)` (clamped to sampled range) |
| `GetArchPosition` | `bool GetArchPosition(double position[3])` |
| `GetArchFrame` | `bool GetArchFrame(double tangent[3], double normal[3], double binormal[3])` |
| `PixelToRay` | `bool PixelToRay(int column, int row, double rowSpacingMm, double origin[3], double direction[3], bool& rayIsComplete)` — `rayIsComplete=false` when depth not chosen; never collapses pixel to unique 3D point without depth |

---

## 8. MRML nodes (DentalViewer)

Export: `VTK_SLICER_DENTALVIEWER_MODULE_MRML_EXPORT`

### 8.1 `vtkMRMLDentalViewerNode` : `vtkMRMLNode`
Header: `.../DentalViewer/MRML/vtkMRMLDentalViewerNode.h`
XML-serialized (`ReadXMLAttributes` / `WriteXML` / `Copy` overridden).

| Attribute | Type | Default |
|---|---|---|
| `ShowArchCenterline` | bool | false |
| `ShowNervePath` | bool | false |
| `WindowWidth` | double | 1500.0 |
| `WindowLevel` | double | 300.0 |
| `ActiveVolumeName` | char* | nullptr |

Standard `vtkSetMacro`/`vtkGetMacro`/`vtkBooleanMacro` (centerline/nerve) and
`vtkSetStringMacro`/`vtkGetStringMacro` (volume name).

### 8.2 `vtkMRMLDentalViewerDisplayNode` : `vtkMRMLDisplayNode`
Header: `.../DentalViewer/MRML/vtkMRMLDentalViewerDisplayNode.h`

| Attribute | Type | Default | Notes |
|---|---|---|---|
| `ShowArchOverlay` | bool | true | `vtkBooleanMacro` |
| `OverlayOpacity` | double | 0.8 | `SetOverlayOpacity` clamps to [0,1]; `vtkGetMacro` getter |

---

## 9. Qt classes

### 9.1 `qSlicerDentalViewerModuleWidget` : `qSlicerAbstractModuleWidget`
Header: `.../DentalViewer/qt/qSlicerDentalViewerModuleWidget.h`
Export: `VTK_SLICER_DENTALVIEWER_MODULE_QT_EXPORT`. `Q_OBJECT`, d-pointer
(`QScopedPointer<Private>`).

| Method | Notes |
|---|---|
| `qSlicerDentalViewerModuleWidget(QWidget* parent = nullptr)` | ctor |
| `setMRMLScene(vtkMRMLScene*)` | override |
| `setup()`, `enter()`, `exit()` | overrides; widget builds UI from display node |

Signals/slots: none declared on the widget itself beyond those inherited from
`qSlicerAbstractModuleWidget` (verified from header).

### 9.2 `qTimStudioDental3DAppMainWindow` : `qSlicerMainWindow`
Header: `Applications/TimStudioDental3DApp/qTimStudioDental3DAppMainWindow.h`
Export: `Q_TIMSTUDIODENTAL3D_APP_EXPORT`. `Q_OBJECT`.
Slots: `on_HelpAboutTimStudioDental3DAppAction_triggered()`.

### 9.3 `qAppStyle` : `qSlicerStyle`
Header: `Applications/TimStudioDental3DApp/Widgets/qAppStyle.h`. `Q_OBJECT`.
Overrides: `standardPalette`, `drawComplexControl`, `drawControl`,
`drawPrimitive`, `tweakWidgetPalette`, `polish`.

---

## 10. Legacy tools (built only with `BUILD_LEGACY_CONVERTER=ON`)

### 10.1 `vtkLegacyCaseReader` : `vtkObject`
Header: `Tools/LegacyCaseConverter/vtkLegacyCaseReader.h`
`struct CatalogEntry { ObjectId; ObjectType (volume|markups|mesh|transform); CoordinateFrame; Units; Evidence; }`

| Method | Notes |
|---|---|
| `OpenReadOnly(path)` | **Currently returns false** — blocking until legacy format spec (T001/T007) exists |
| `HasFormatSpecification()` | Always false today |
| `GetCatalog()`, `Close()`, `IsOpenHasData()` | |

### 10.2 `vtkLegacyCaseConverter` : `vtkObject`
Header: `Tools/LegacyCaseConverter/vtkLegacyCaseConverter.h`
`enum class ObjectState { NotAttempted, Converted, Failed, ModuleNotReady }`

| Method | Notes |
|---|---|
| `SetModuleReadiness(module, ready)` | |
| `Convert(reader, outputDir)` | Fixed order: measurements/arch → implant → mesh → segmentation; refuses complete on any failure |
| `IsComplete()`, `GetReport()`, `RenderReport()` | |