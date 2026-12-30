# 09 — Geometry Data Model

## 1. Frames and conversions (Verified: `vtkDentalCoordinateService.h`)

| Frame | Meaning | Used by |
|---|---|---|
| **IJK** | integer voxel indices (0-based) | volume grids, label maps, slice offsets |
| **LPS** | DICOM patient frame (mm): X=Left, Y=Posterior, Z=Superior | DICOM validation, legacy frames |
| **RAS** | Slicer/VTK world (mm): X=Right, Y=Anterior, Z=Superior | all TimStudio APIs |

Conversions:
- `VoxelToPhysical(ijk, spacing, origin, dirCosines[9], outputSpace, out)` —
  outputSpace 0=LPS, 1=RAS.
- `PhysicalToVoxel` — inverse, floor to integer.
- `VoxelToRasMatrix` → `vtkMatrix4x4` (equals Slicer IJKToRASMatrix).
- `LpsToRasDirectionCosines`: RAS = diag(−1,−1,1)·LPS.
- Direction cosines: row-major 9 doubles, IJK→LPS (DICOM
  ImageOrientationPatient convention: row cosines then column cosines).

Validation helpers: `IsOrthonormal` (tolerance default 1e-4), `AreConsistent`
(max abs component difference), `IsValidSpacing` (finite, > 0).

## 2. Mesh model (Verified)

```
points:    std::vector<double>   // xyz triplets, world mm (RAS after transform)
triangles: std::vector<int>      // index triplets into points
```

- Produced by `vtkDentalScanReader` (STL/PLY/OBJ; de-indexed for indexed
  formats; empty triangles ⇒ point cloud).
- Consumed by `vtkDentalClearance` (implant local + placement[16]; reference
  world points + optional triangles), `vtkDentalScanRegistration` (moving/fixed
  point sets), `vtkSlicerDentalSegmentationModuleLogic::ExtractSurface`
  (marching-cubes output in world RAS mm).
- Units must be confirmed (`ReadWithConfirmation`, "mm"/"m") — STL/OBJ carry no
  unit metadata by design rule.

## 3. Volume / label-map model (Verified)

- Scalar volume: `vtkImageData` (physical space with IJKToRAS direction) — CPR
  input.
- Label maps: `std::vector<unsigned char>` on IJK grid; mask files store
  dims + spacing + originRAS + ijkToRAS[16]; `LoadMask` rejects geometry
  mismatch (Verified).

## 4. Curve model — dental arch (Verified: `vtkDentalArchSampler.h`)

- Input: control points (world mm) → Catmull-Rom spline; arc-length table
  (default resolution 500) makes `ArcLengthAt` O(1).
- Output per sample k: `Position[k]`, `Tangent[k]` (direction of travel),
  `Normal[k]` (in-plane, toward arch interior), `Binormal[k] = T × N` (unit).
- Degenerate input (duplicates, zero length, non-finite) is reported, never
  silently sampled.

## 5. CPR output model (Verified: `vtkDentalCPRReconstructor.h`)

- 2D grayscale `vtkImageData`: width = arch samples (step `SampleStepMm`,
  default 1.0 mm), height = `OutputHeight` voxels (default 256) across slab
  thickness (`SlabThicknessMm`, default 20.0 mm), spacing `OutputSpacingMm`
  (default 1×1 mm).
- Projection modes: MAX (default), MEAN, MIN.

## 6. Panoramic ray model (Verified: `vtkSlicerDentalPanoramaModuleLogic.h`)

- Pixel (column j along arch, row i across slab) → ray:
  origin = arch position + normal·rowOffset, direction = binormal.
- **Design invariant**: a pixel is never collapsed to a unique 3D point until a
  depth is chosen (`rayIsComplete=false` when depth < 0).

## 7. Placement model (Verified: DentalImplant headers)

- Catalog entry: `Code, DiameterMM, LengthMM, Axis(x,y,z unit), Units="mm",
  MeshVersion` — validated (`ValidateEntry`).
- Placement: `ImplantCode + PositionRAS[3] + RotationZDeg + Label`; the single
  4×4 matrix from `BuildPlacementTransform` (implant axis +Z local) is shared by
  MPR/CPR/3D views so views cannot disagree (T024 requirement).
- `WorldToImplantLocal` applies the inverse.

## 8. Nerve pathway model (Verified: `vtkSlicerDentalNerveModuleLogic.h`)

- Polyline of `PathPoint { PositionRAS[3], RadiusMM }`; validated on every
  mutation (finite, positive radii, min count); projection to arbitrary slice
  planes returns (u,v) with tolerance-based skipping; atomic JSON persistence.

## 9. Case manifest model (Verified: `vtkDentalCaseStore.h`)

JSON fields: `formatVersion` (current = 1), `caseId`, `dicomSourcePath`,
`units`, `transformMatrix` (RAS, 16 doubles row-major), `createdAtUtc`, `notes`.
One `.manifest.json` per case under `CaseDirectory`; atomic write.

## 10. What the model does NOT contain (gaps)

- No normals, no texture coordinates, no UV model (Verified — none in any
  header). Migration code needing them must compute/generate (e.g.
  `vtkPolyDataNormals`, `vtkTextureMapToPlane`).
- No triangle-strip representation (Triangular faces only).
- No material/color attached to geometry in TimStudio classes — appearance is a
  display-node concern (Slicer side).