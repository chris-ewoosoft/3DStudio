# 05 — Open Inventor → TimStudio Mapping

## Ground rules

- **The TimStudio repo contains no Open Inventor code and no scene-graph API of
  its own.** TimStudio is a Slicer application: scene content lives in the
  **MRML scene** (`vtkMRMLScene`) and rendering happens through **VTK**
  (pinned inside Slicer 5.12.4).
- Therefore mappings below are **conceptual**: each Open Inventor construct is
  mapped to the Slicer/VTK mechanism that plays the same role. Where the mapping
  relies on the pinned Slicer/VTK library rather than on TimStudio code, the
  confidence is *Partial* or *Unknown* and the target must be re-verified
  against the Slicer headers at integration time.
- Confidence legend:
  - **Verified** — mapping backed by code in this repository.
  - **Partial** — target API exists in the pinned Slicer/VTK stack but is not
    exercised by TimStudio code; behavior differences likely.
  - **Unknown** — no verified equivalent; custom implementation required.

## Mapping table

| # | Open Inventor concept | TimStudio/Slicer/VTK equivalent | Headers (target) | Confidence |
|---|---|---|---|---|
| 1 | Scene graph root (`SoSceneGraph`) | `vtkMRMLScene` + node hierarchy (MRML nodes/folders) | `vtkMRMLScene.h` (Slicer) | Partial |
| 2 | `SoSeparator` | MRML node + display node pair; VTK grouping via `vtkRenderer` + `vtkActorCollection`; for pure VTK scenes use `vtkAppendFilter`/grouped actors | Slicer MRML | Partial |
| 3 | `SoGroup` | Same as #2 (MRML has no arbitrary-depth transform group; use per-node transforms) | Slicer MRML | Partial |
| 4 | `SoTransform` | `vtkMRMLNode::SetNodeReferenceID` + `SetMatrixNode` (link transform node) or `vtkAbstractTransform` on actors; TimStudio uses explicit 16-double matrices (e.g. `GetPlacementTransform`) | `vtkMRMLTransformNode.h` | Partial |
| 5 | `SoMaterial` | `vtkPolyDataMapper` + `vtkProperty` (color, specular, opacity); for models: `vtkMRMLModelDisplayNode::SetColor/ SetOpacity` | VTK/Slicer | Partial |
| 6 | `SoShape` (generic) | `vtkActor` + `vtkPolyDataMapper` | VTK | Partial |
| 7 | `SoCoordinate3` | `vtkPoints` / `vtkFloatArray` | VTK | Verified (used throughout DentalCore: `vtkPoints` in `vtkDentalArchSampler::SetControlPoints`) |
| 8 | `SoIndexedFaceSet` | `vtkPolyData` + `vtkCellArray` (polys) fed to `vtkPolyDataMapper`; TimStudio mesh data model: `std::vector<double>` points + `std::vector<int>` triangles (`vtkDentalScanReader::GetPoints/GetTriangles`, `vtkDentalClearance::SetReferenceSurface`) | VTK; TimStudio headers verified | Verified (data model) / Partial (render path) |
| 9 | `SoIndexedTriangleStripSet` | `vtkCellArray` with triangle strips (`vtkTriangleStrip` cells) — supported by VTK but **not used anywhere in TimStudio** | VTK | Partial |
| 10 | `SoSphere` | `vtkSphereSource` + mapper, or Slicer markups fiducial | VTK | Partial |
| 11 | `SoCube` | `vtkCubeSource` | VTK | Partial |
| 12 | `SoCylinder` | `vtkCylinderSource`; dental analogue: implant axis from `BuildPlacementTransform` (`vtkSlicerDentalImplantModuleLogic.h`) | VTK; TimStudio verified for placement math | Partial |
| 13 | `SoCone` | `vtkConeSource` | VTK | Partial |
| 14 | `SoCamera` | `vtkCamera` owned by `vtkRenderer`; Slicer: `vtkMRMLViewNode` + `vtkMRMLInteractionNode` | Slicer/VTK | Partial |
| 15 | `SoPerspectiveCamera` | `camera->ParallelProjectionOff()` on `vtkCamera` | VTK | Partial |
| 16 | `SoOrthographicCamera` | `camera->ParallelProjectionOn()` + `ParallelScale`; Slicer MPR views are orthographic by convention | VTK/Slicer | Partial |
| 17 | `SoLight` / light kit | `vtkLightKit` (Slicer default) or explicit `vtkLight`; TimStudio does **not** manage lights — Slicer's view setup does | Slicer | Partial |
| 18 | `SoTexture2` | `vtkTexture` + `vtkTextureMapToPlane` on mapper; volume textures via `vtkMRMLVolumePropertyNode` transfer functions | VTK/Slicer | Partial |
| 19 | `SoSwitch` | Display-node visibility: `vtkMRMLDisplayNode::SetVisibility` / TimStudio `ShowArchOverlay` (`vtkMRMLDentalViewerDisplayNode.h`), `ShowArchCenterline`/`ShowNervePath` (`vtkMRMLDentalViewerNode.h`) | TimStudio verified | **Verified** |
| 20 | `SoSelection` | Slicer selection system: `vtkMRMLSelectionNode` + `qSlicerLogic` selection handlers | Slicer | Partial |
| 21 | `SoRayPickAction` | `vtkCellPicker` / `vtkPropPicker` / `vtkWorldPointPicker` driven from the interactor; Slicer subject hierarchy pick handling | VTK/Slicer | Partial |
| 22 | `SoEventCallback` | `vtkObserver` on the render window interactor, or Qt events on the embedded render widget; Slicer `vtkAbstractInteractorStyle` subclassing | VTK/Qt | Partial |
| 23 | `SoClipPlane` | `vtkPlaneCollection` on mapper (`SetClippingPlanes`) or geometry clipping (`vtkClipPolyData`, `vtkBoxClipDataSet` for volumes); TimStudio policy layer: `vtkDentalVolumeController::AddClippingPlane(origin[3], normal[3])` (`vtkDentalVolumeController.h`) — **skeleton, not wired to renderer** | TimStudio verified (policy) / VTK Partial | Partial |
| 24 | `SoDrawStyle` | `vtkProperty::SetRepresentationToWireframe/Surface/Points`, `SetLineWidth` | VTK | Partial |
| 25 | `SoTransparencyType` | `vtkProperty::SetOpacity` (blend); volume transparency via `vtkMRMLVolumePropertyNode`; TimStudio overlay opacity: `SetOverlayOpacity` clamped [0,1] (`vtkMRMLDentalViewerDisplayNode.h`) | TimStudio verified (policy) | Partial |

## Explicit gaps (no equivalent found — must be reported, not assumed)

1. **No `SoSeparator`-style free transform nesting.** MRML transform nodes attach
   to *nodes*, not to arbitrary subtrees. Migration logic that relied on deep
   `SoTransform` stacks must be flattened into per-node `vtkMatrix4x4`s.
   Complexity: **High**.
2. **No field-level `SoCoordinate3` editing API in TimStudio.** TimStudio mesh
   data flows through plain `std::vector<double>`/`vtkPoints` containers
   (Verified). Rebuilding geometry means rebuilding `vtkPolyData`.
   Complexity: Medium.
3. **No interactive picking/selection code exists in TimStudio** (Verified: no
   picker usage in the repo). Selection must be built on Slicer's
   `vtkMRMLSelectionNode` machinery or raw VTK pickers. Complexity: **High**.
4. **`SoEventCallback` has no direct TimStudio analog** — the only Qt event
   wiring verified is `qSlicerDentalViewerModuleWidget` (checkbox/spinbox →
   display node) and the About action slot. Complexity: Medium.
5. **Volume-rendering clipping planes are policy-only** (`vtkDentalVolumeController`
   skeleton). Renderer wiring (T013) is pending. Complexity: Medium.

## Migration complexity summary

| Complexity | Count | Items |
|---|---|---|
| Low | 5 | SoCoordinate3, SoSwitch, SoDrawStyle, SoTransparencyType (policy), SoSphere/SoCube/SoCylinder (simple primitives) |
| Medium | 12 | SoSeparator/SoGroup (flattening), SoMaterial, SoShape, SoIndexedFaceSet, SoIndexedTriangleStripSet, SoCamera family, SoTexture2, SoLight, SoClipPlane, SoEventCallback, SoRayPickAction |
| High | 3 | Deep transform stacks, interactive selection/picking, volume-render wiring (pending T013) |

| Confidence | Count |
|---|---|
| Verified | 2 (SoCoordinate3 data model, SoSwitch visibility) — plus TimStudio-side policies for clipping/transparency |
| Partial | 22 |
| Unsupported (explicit gaps) | 5 listed above |