# 12 — Migration Recommendations

## 1. Recommended migration strategy

**Phase A — Data & persistence first (low risk, high value).**
Port Open Inventor scene *data* (meshes, transforms, materials metadata) into
TimStudio's verified data model: `std::vector<double>` points + triangle
indices, 16-double RAS matrices, JSON manifests via the atomic writer. All of
this is Verified and unit-tested (6 ctest suites).

**Phase B — Viewer wiring (medium risk).**
Use **DentalViewer** as the POC module (see §4): it is the only module with a
complete MRML node + display node + Qt widget chain. Wire
`vtkDentalVolumeController` policy → `vtkMRMLVolumeRenderingDisplayNode`
(task T013) before porting any rendering-dependent behavior.

**Phase C — Interaction (highest risk).**
Rebuild picking/selection/event handling on Slicer's
`vtkMRMLSelectionNode`/subject-hierarchy or raw VTK pickers. There is no
TimStudio code to lean on (Verified).

**Phase D — Legacy conversion.**
Only after the legacy format spec (T001/T007) is delivered; `vtkLegacyCaseReader`
is deliberately blocking until then. The fixed conversion order
(measurements/arch → implant → mesh → segmentation) and "refuse complete on any
failure" rule must be preserved.

## 2. Behavioral invariants to preserve

These are explicit design rules in the codebase; the migrated app must keep them:

1. Never conclude "safe"/complete on incomplete data (Clearance status,
   PlanningReport, LegacyCaseConverter).
2. Units must be confirmed for unit-less mesh formats (ScanReader).
3. Pixel→3D collapse only when depth is chosen (Panorama `rayIsComplete`).
4. One placement transform shared across MPR/CPR/3D (Implant T024).
5. Atomic tmp→verify→rename for every persisted file.
6. Undo available for registration and implant placement.
7. RAS world frame everywhere; LPS only at the DICOM boundary.

## 3. Top 20 migration risks

| # | Risk | Mitigation |
|---|---|---|
| 1 | Skeleton classes give the illusion of working rendering (VolumeController, ViewerLogic) | Verify wiring status before use; complete T013 first |
| 2 | No picking/selection code exists — OI interaction workflows have no direct target | Build on Slicer selection stack; prototype early |
| 3 | Deep `SoTransform` stacks cannot be represented 1:1 in MRML | Flatten to per-node matrices; write a stack-flattening converter |
| 4 | LPS/RAS sign flips (diag(−1,−1,1)) cause mirrored scenes if missed | Always route through `vtkDentalCoordinateService`; add regression tests |
| 5 | Unit ambiguity in STL/OBJ (mm vs m) silently scales models 1000× | Keep `ReadWithConfirmation` mandatory |
| 6 | Brute-force distance/ICP O(n·m) — dense scans stall the UI | Add KD-tree (planned P2 item) before porting dense meshes |
| 7 | Flat-only JSON parser misreads nested structures | Use vtkJson for anything but TimStudio-written files |
| 8 | `vtkGetObjectMacro` does not increment refcount — spurious Register/Delete corrupts state | Enforce smart pointers; code review rule |
| 9 | MRML node deletion outside scene transactions crashes/misbehaves | Always `RemoveNode` inside transactions |
| 10 | Legacy format spec missing — reader is a deliberate blocker | Do not guess the format; wait for T001/T007 |
| 11 | Full superbuild not yet confirmed green end-to-end | Re-run build attempt; gate migration on it |
| 12 | Manifest formatVersion=1 has no migration path to v2 | Design versioned upgrader now |
| 13 | No normals/UV in geometry model — smooth shading lost vs OI | Compute with `vtkPolyDataNormals`; document per-asset |
| 14 | VRAM estimate magic 1.33 factor may under-provision GPU | Treat as advisory; measure on target hardware |
| 15 | Multi-view sync (MPR/CPR/3D) only exists as logic skeletons | Implement via Slicer ViewControllers; test view agreement |
| 16 | Thread-safety undocumented; classes hold unlocked vectors | Main-thread only; snapshot data before threading |
| 17 | Clipping planes stored as policy but not applied — visual parity fails | Complete renderer wiring before visual QA |
| 18 | De-indexed meshes blow up memory on large scans | Stream/decimate; monitor point-vector growth |
| 19 | Qt widget bindings are minimal (2 controls) — most OI UI behavior has no target yet | Enumerate OI UI features; map each to MRML attributes |
| 20 | Release gate forbids Open Inventor runtime — accidental OI DLL shipping fails packaging | Keep `CheckNoOpenInventor.cmake` in CI |

## 4. Recommended first POC module: **DentalViewer**

Rationale (all Verified):
- Only module with the full MRML → display node → Qt widget chain
  (`vtkMRMLDentalViewerNode`, `vtkMRMLDentalViewerDisplayNode`,
  `qSlicerDentalViewerModuleWidget`), including XML serialization and clamped
  opacity binding.
- Exercises the two highest-value migration concerns first: scene persistence
  (MRML XML) and display-state binding (closest analog to OI field
  manipulation).
- Small enough to validate the toolchain end-to-end (build + ctest + run).

POC scope proposal:
1. Load a case via `vtkDentalCaseStore` + `vtkDentalScanReader`.
2. Display the mesh through a `vtkMRMLModelNode` in the DentalViewer module.
3. Bind overlay visibility/opacity through the existing display node.
4. Apply a Bone/Tooth preset through `vtkDentalVolumeController` **after**
   wiring T013 (or directly on the volume property node as interim).
5. Verify save/reload round-trip preserves all state.

## 5. Summary (required statistics)

| Metric | Value | Basis |
|---|---|---|
| Public classes | **28** (25 `vtkObject`-derived incl. 2 tools, 2 MRML nodes, 3 Qt widgets — `vtkDentalJsonFields` is header-only) | All public headers read |
| Public methods (approx.) | **~150** (counted from 04-api-reference tables; excludes inherited VTK/Qt boilerplate like New/PrintSelf/Register) | Header scan |
| Major functional modules | **13** (6 libraries + 7 loadable modules; + app layer + optional converter tool) | CMake structure |
| OI mappings — Verified | **2** (SoCoordinate3 data model, SoSwitch visibility) + 2 TimStudio policy-side (clipping, transparency) | 05-mapping |
| OI mappings — Partial | **22** | 05-mapping |
| OI mappings — Unsupported/explicit gaps | **5** (transform nesting, picking, events, render-level clipping, strip sets) | 05-mapping |
| Skeleton classes | **6** (VolumeController, ViewerLogic, DICOMLogic, SegmentationLogic, NerveLogic, LegacyCaseReader) | Header docs |
| Registered unit tests | **6** ctest suites | CMake test registrations |
| TODO/FIXME in source | **0** (deferred work tracked in plan.md T001–T034) | Exhaustive grep |

**Recommended first POC: DentalViewer module** (see §4).