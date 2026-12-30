# 07 — Memory Management and Lifecycle

## 1. Observed patterns (Verified)

### 1.1 VTK reference counting — dominant pattern
Every TimStudio class except the Qt widgets derives from `vtkObject` and uses
the standard VTK factory/ref-count pattern:

- `static ClassName* New()` on every class (28/28 classes except the 3 Qt
  widgets and header-only JSON helpers).
- Constructors/destructors are `protected` with copy/assignment deleted —
  instances must come from `New()`.
- Getters that return owned VTK objects use `vtkGetObjectMacro`
  (`vtkDentalCPRReconstructor::InputVolume`, `ArchSampler`;
  `vtkSlicerDentalPanoramaModuleLogic::ArchSampler`). **`vtkGetObjectMacro`
  does NOT increment the reference count** — callers must not `Register()` the
  result and must not delete it.

### 1.2 Qt layer — d-pointer ownership
- `qSlicerDentalViewerModuleWidget` uses `QScopedPointer<Private>` with
  `Q_DECLARE_PRIVATE` — the widget owns its implementation; destruction order is
  handled by Qt parent/child plus the scoped pointer.
- `qTimStudioDental3DAppMainWindow` and `qAppStyle` follow the same
  Slicer template (`Q_DISABLE_COPY`, pimpl for the main window).

### 1.3 MRML ownership
- MRML nodes (`vtkMRMLDentalViewerNode`, `vtkMRMLDentalViewerDisplayNode`) are
  owned by the `vtkMRMLScene`. Never delete a node directly; use
  `scene->RemoveNode(node)`.
- Node attributes serialize via `ReadXMLAttributes`/`WriteXML`/`Copy`
  (both custom nodes override all three).

### 1.4 File I/O lifecycle — atomic writes
- `vtkDentalAtomicFileWriter`: write `<path>.tmp` → read back and verify →
  rename into place. On failure the temp file is removed and
  `GetLastErrorMessage()` explains why. Used by `vtkDentalJsonFileIO`,
  `vtkDentalCaseStore`, nerve `Save`, implant placement `Save`.
- Consequence for migration: interrupted writes can never corrupt an existing
  case file. Keep this pattern for all new persistence code.

### 1.5 Undo stacks
- `vtkSlicerDentalImplantPlacementController` keeps a **bounded** undo stack of
  full `Placements` snapshots (`std::vector<std::vector<Placement>>`); every
  mutation pushes previous state via `PushUndo()`.
- `vtkDentalScanRegistration` keeps the pre-registration transform
  (`OriginalTransform[16]`) and restores it on `Undo()`.

## 2. Risks identified

| # | Risk | Evidence | Severity |
|---|---|---|---|
| R1 | `vtkGetObjectMacro` misuse: migrating code from Open Inventor (`SoDB::getByName` returns borrowed refs) may add spurious `Register()` calls | Pattern is standard VTK but a common OI-migration mistake | Medium |
| R2 | MRML node deletion outside scene transactions | No guard exists in code; Slicer convention must be followed | Medium |
| R3 | Raw `char* ActiveVolumeName` in `vtkMRMLDentalViewerNode` — freed in destructor; string macros handle it, but manual `Set` with `strdup` semantics required | Verified in header (`char* ActiveVolumeName{nullptr}`) | Low |
| R4 | No GPU-resource ownership tracking in TimStudio: `vtkDentalVolumeController` estimates VRAM but owns no GPU buffers | Verified (skeleton) | Medium |
| R5 | Legacy converter holds `vtkLegacyCaseReader&` reference in `Convert()` — caller must keep reader alive for the call duration | Verified from header signature | Low |

## 3. Recommendations for safe migration

1. **Use `vtkNew<>` / `vtkSmartPointer<>`** for all new objects; avoid raw
   `New()` + manual `Delete()` except where an API takes ownership.
2. **Never delete MRML nodes**; go through the scene.
3. **Do not Register objects returned by `vtkGetObjectMacro`.**
4. **Keep the atomic-write pattern** for any new persistence (JSON manifests,
   masks, reports).
5. **Wrap renderer wiring** (when T013 lands) so display-node lifetimes are
   managed by the scene; controllers should observe node deletion rather than
   hold raw pointers to renderers.
6. **Thread affinity**: all classes are single-thread (main/UI thread). If the
   migrated app introduces worker threads, snapshot data (copies of point
   vectors) before crossing threads — the classes hold plain `std::vector`s with
   no locking.

## 4. Destruction order notes

- Static destruction order is irrelevant: all long-lived objects are
  ref-counted or scene-owned.
- Qt widgets: `qSlicerModuleModuleWidget::exit()` is the correct place to drop
  UI-side references to MRML nodes (pattern used by
  `qSlicerDentalViewerModuleWidget::exit()` — Verified from header/impl).