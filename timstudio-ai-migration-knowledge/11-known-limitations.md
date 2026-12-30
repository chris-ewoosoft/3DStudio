# 11 — Known Limitations

## 1. Skeleton / unwired APIs (biggest limitation)

The following classes store policy/state but are **not connected to live Slicer
MRML nodes or VTK renderers** (each header explicitly says "Skeleton"):

| Class | Header evidence | Missing wiring |
|---|---|---|
| `vtkDentalVolumeController` | "Skeleton implementation... At integration time the setters map onto vtkMRMLVolumeRenderingDisplayNode" | T013: presets/ROI/clip planes not applied to renderer |
| `vtkSlicerDentalViewerModuleLogic` | "Skeleton implementation... actual MRML nodes are accessed through the standard Slicer ViewControllers at integration time" | MPR coordination not wired |
| `vtkSlicerDentalDICOMModuleLogic` | "Full DCMTK-backed loading is wired in when the legacy sample data (T007) is available" | No actual DICOM loading |
| `vtkSlicerDentalSegmentationModuleLogic` | "Skeleton scope for Phase 5... Full GUI wired by the module's Qt layer" | No GUI/logic-to-node binding |
| `vtkSlicerDentalNerveModuleLogic` | "Skeleton scope for Phase 5" | No 3D/MPR projection rendering |
| `vtkLegacyCaseReader` | `HasFormatSpecification()` always false — blocking until T001/T007 spec | Legacy format parsing unimplemented |

**Migration consequence**: any Open Inventor feature that depended on live
rendering behavior (picking, clipping, transparency updates) currently has a
policy-layer target only; the renderer glue must be written.

## 2. Missing Open Inventor equivalents (explicit, per 05-mapping)

1. Free transform nesting (`SoSeparator`/`SoTransform` stacks) — flatten to
   per-node matrices.
2. Interactive picking/selection — zero picker code in repo.
3. Event callbacks — only Qt widget bindings verified.
4. Volume clipping at render level — pending T013.
5. Triangle-strip geometry (`SoIndexedTriangleStripSet`) — no representation in
   TimStudio data model (triangles only).
6. Normals/UV/texture-coordinate storage — absent from the geometry model.
7. Light management — delegated entirely to Slicer.

## 3. Performance limitations (documented in code/review)

- `vtkDentalClearance::MinPointSetDistanceMM` and ICP correspondence are
  brute-force O(n·m) — no KD-tree yet (deferred review item P2 #4/#5). For
  dense meshes (>100k points) expect multi-second evaluations.
- `vtkDentalScanRegistration::ICPStep` uses nearest-point search without
  spatial acceleration.
- `vtkDentalCPRReconstructor::ReconstructColumn` resamples per column with
  trilinear interpolation on CPU; large panoramas are single-threaded.
- VRAM estimation uses a magic 1.33× pyramid overhead constant (flagged in
  senior review; not derived from a measured model).

## 4. Robustness limitations

- JSON handling (`vtkDentalJsonFields.h`) is **flat-object-only**; nested JSON
  or arrays of arrays will silently misparse. Use vtkJson for arbitrary input.
- `vtkDentalScanReader` de-indexes indexed formats into triangle order — memory
  grows with vertex count × 3; large scans (1M+ triangles) produce very large
  point vectors.
- `EstimateVolumeVramMib` is advisory; no enforcement.

## 5. TODO/FIXME items

Verified by exhaustive grep: **no TODO/FIXME markers** exist in
`Extensions/` or `Applications/`. Deferred work is tracked instead in
`D:\TimStudio\plan.md` (tasks T001–T034) and the review backlog
(P2/P3 items: KD-tree ICP/clearance, SegmentsIntersect doc, vtkCommand events,
ScanReader copy-paste cleanup, VolumeController W/L wiring, magic 1.33).

## 6. API instability

- The API surface is young (Phases 1–6 of an in-progress roadmap). Skeleton
  classes will gain renderer wiring; signatures documented here may gain
  overloads (e.g. MRML-node-aware setters).
- `vtkMRMLDentalViewerNode::ActiveVolumeName` is a `char*` string attribute —
  consumers should treat it as borrowed and null-able.
- Manifest `formatVersion = 1`: forward-compat migration code must be written
  before version 2 exists.

## 7. Areas requiring custom implementation during migration

1. Renderer glue for volume presets/ROI/clipping (T013).
2. Picking/selection layer over Slicer subject hierarchy.
3. Legacy Open Inventor file parsing (blocked on format spec T001/T007).
4. Normal computation + smooth-shading pipeline for imported meshes.
5. Multi-view (MPR/CPR/3D) synchronization beyond the current logic skeletons.