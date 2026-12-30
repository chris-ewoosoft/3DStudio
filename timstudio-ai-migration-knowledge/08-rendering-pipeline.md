# 08 — Rendering Pipeline

## 1. Where rendering lives

TimStudio does not implement its own renderer. Rendering is provided by the
pinned Slicer 5.12.4 stack:

- **Window/rendering**: `vtkGenericOpenGLRenderWindow` inside Slicer's
  `qSlicerViewersContainer` (Slicer platform code — not in this repo).
- **Scene content**: MRML nodes → display nodes → VTK actors/mappers.
- **Interactor**: `vtkInteractorStyleTrackballCamera`-family styles managed by
  Slicer's `vtkMRMLInteractionNode`.

What TimStudio contributes is a **policy layer** (`vtkDentalVolumeController`,
Verified as skeleton) that is intended to configure Slicer's VolumeRendering
module at integration time (T013, pending).

## 2. Pipeline diagram

See [diagrams/rendering-pipeline.mmd](diagrams/rendering-pipeline.mmd).

```mermaid
flowchart LR
    DICOM["DICOM series<br/>(validated by DentalDICOM logic)"] --> VOL["vtkMRMLScalarVolumeNode"]
    VOL --> VRN["vtkMRMLVolumeRenderingDisplayNode<br/>+ vtkMRMLVolumePropertyNode (transfer function)"]
    CTRL["vtkDentalVolumeController<br/>(presets W/L, ROI, clip planes, quality)<br/>[PENDING WIRING T013]"] -.-> VRN
    MESH["vtkDentalScanReader (STL/PLY/OBJ)"] --> MODEL["vtkMRMLModelNode + DisplayNode"]
    ARCH["vtkDentalArchSampler"] --> CPR["vtkDentalCPRReconstructor"] --> PANO["Panorama vtkImageData"]
    CPRV["vtkMRMLDentalViewerNode/DisplayNode"] --> QT["qSlicerDentalViewerModuleWidget"]
    VRN --> REN["vtkRenderer (OpenGL2)"]
    MODEL --> REN
    PANO --> REN
```

## 3. Volume rendering configuration (policy layer — Verified)

From `vtkDentalVolumeController.h` / implementation:

| Setting | Values | Notes |
|---|---|---|
| Quality mode | `Interactive=0` (lower-res sampling), `Static=1` (full sampling) | Policy only until wired |
| Presets | `Bone` → W=1500/L=300; `Tooth` → W=2500/L=600; `Custom` | `ApplyPreset(name)` |
| ROI | Axis-aligned box `[xmin xmax ymin ymax zmin zmax]` in RAS mm; validated finite & non-degenerate | Maps to volume crop at wiring time |
| Clipping planes | `AddClippingPlane(origin[3], normal[3])` → plane index, −1 on failure | Stored as `std::array<double,6>` (origin+normal) |
| VRAM estimate | `EstimateVolumeVramMib(dims, bytesPerVoxel)` with a **1.33× pyramid overhead factor** (implementation constant; flagged as magic number in review) | `FitsInVramBudget(dims, bytesPerVoxel, budgetMib)` |

## 4. Coordinate systems and matrices (Verified)

- World frame: **RAS (mm)** everywhere in TimStudio APIs (header docs state this
  explicitly for Clearance, Measurement, Nerve, Registration, Viewer logic).
- DICOM patient frame: **LPS**; conversion RAS = diag(−1,−1,1)·LPS
  (`LpsToRasDirectionCosines`).
- Transform representation: **16 doubles, row-major 4×4**
  (`transformRAS` in case manifest, `placement[16]`, `resultingTransform[16]`).
  This matches VTK `vtkMatrix4x4::DeepCopy` ordering conventions.
- Voxel frame: IJK integer indices; `VoxelToRasMatrix` reproduces Slicer's
  `IJKToRASMatrix` (header comment, Verified).

## 5. Vertex / index formats (Verified)

- Points: `std::vector<double>` xyz triplets (scan reader output, clearance
  inputs, registration inputs, measurement inputs).
- Triangles: `std::vector<int>` index triplets into the point list
  (`GetTriangles`, `SetReferenceSurface`). De-indexed triangle order for indexed
  source formats.
- Label maps: `std::vector<unsigned char>` on the volume IJK grid
  (segmentation logic).
- Normals: **not stored** by TimStudio classes; surface extraction
  (`ExtractSurface`) outputs points+triangles only. Migration code needing
  normals must compute them (e.g. `vtkPolyDataNormals`) — **[ASSUMPTION: no
  verified normal-caching API exists]**.

## 6. Lighting model

No light management code exists in TimStudio (Verified). Slicer's default view
setup (light kit) applies. Open Inventor `SoLight` configurations must be
replaced by Slicer view lighting or explicit `vtkLight` — see mapping doc,
row 17.

## 7. Transparency / depth / clipping

- Overlay opacity policy: `vtkMRMLDentalViewerDisplayNode::SetOverlayOpacity`
  clamped [0,1], default 0.8 (Verified).
- Volume transparency: via `vtkMRMLVolumePropertyNode` transfer functions at
  wiring time (pending).
- Clipping: policy stored in `vtkDentalVolumeController`; renderer application
  pending (T013).
- Depth buffer: standard OpenGL2 defaults from Slicer's render window; nothing
  custom in TimStudio (Verified — no depth-peel or custom depth code).

## 8. GPU resource handling

- No explicit GPU resource management in TimStudio (Verified).
- VRAM budgeting is advisory only (`EstimateVolumeVramMib` /
  `FitsInVramBudget`) — caller must warn; the class does not allocate.
- Migration rule: let Slicer's VolumeRendering GPU pyramids own GPU memory; do
  not create parallel GPU copies of volumes.