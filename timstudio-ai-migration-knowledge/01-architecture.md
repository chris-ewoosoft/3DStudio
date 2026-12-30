# 01 — Architecture

> Verified facts cite source paths relative to `D:\TimStudio`.
> **[ASSUMPTION]** marks anything not directly evidenced in source.

## 1. Overall architecture

TimStudio Dental 3D is a **3D Slicer custom application** built with the Slicer
Superbuild pattern:

- `D:\TimStudio\CMakeLists.txt` is the superbuild root. It downloads and builds
  Slicer (pinned `GIT_TAG 4e21c19d8360242d88d6ca2490bf52400441b8e1`, v5.12.4)
  into a separate build tree, then builds the TimStudio extensions against the
  installed Slicer package.
- Extensions are declared via `Slicer_EXTENSION_SOURCE_DIRS`, which contains
  `Applications/TimStudioDental3DApp` and `Extensions/DentalCore`
  (verified: `CMakeLists.txt`, `Slicer_EXTENSION_SOURCE_DIRS` block).
- The application layer is a thin subclass of Slicer's main window
  (`qTimStudioDental3DAppMainWindow : qSlicerMainWindow`), following the
  canonical Slicer custom-application template.

Layered view (top → bottom):

```mermaid
flowchart TB
    subgraph AppLayer["Application layer — Applications/TimStudioDental3DApp"]
        MAIN["Main.cxx<br/>(qSlicerApplicationHelper bootstrap)"]
        MW["qTimStudioDental3DAppMainWindow<br/>: qSlicerMainWindow"]
        STYLE["qAppStyle : qSlicerStyle"]
    end
    subgraph ExtLayer["Extension layer — Extensions/DentalCore"]
        subgraph MRMLNode["MRML nodes (DentalViewer/Modules/Loadable/DentalViewer/MRML)"]
            NODE["vtkMRMLDentalViewerNode"]
            DN["vtkMRMLDentalViewerDisplayNode"]
        end
        subgraph Logic["Module logic (vtkSlicer*ModuleLogic)"]
            L1["vtkSlicerDentalViewerModuleLogic"]
            L2["vtkSlicerDentalDICOMModuleLogic"]
            L3["vtkSlicerDentalMeasurementModuleLogic"]
            L4["vtkSlicerDentalSegmentationModuleLogic"]
            L5["vtkSlicerDentalNerveModuleLogic"]
            L6["vtkSlicerDentalImplantModuleLogic<br/>+ PlacementController + PlanningReport"]
            L7["vtkSlicerDentalPanoramaModuleLogic"]
        end
        subgraph QT["Qt widgets (DentalViewer/qt)"]
            W["qSlicerDentalViewerModuleWidget<br/>: qSlicerModuleModuleWidget"]
        end
        subgraph Libs["Support libraries (Extensions/DentalCore/Libraries)"]
            SUP["DentalSupport"]
            IO["DentalIO"]
            CPR["DentalCPR"]
            GEO["DentalGeometry"]
            REG["DentalRegistration"]
            REN["DentalRendering"]
        end
    end
    subgraph SlicerLayer["Slicer platform (pinned 5.12.4)"]
        SCENE["vtkMRMLScene"]
        VOLNODE["vtkMRMLVolumeNode / VolumeRendering nodes"]
        MODELN["vtkMRMLModelNode / DisplayNode"]
        INTERACT["vtkGenericOpenGLRenderWindow + vtkInteractorStyle"]
    end
    MAIN --> MW --> EXT
    MW --> SCENE
    W --> NODE & DN
    L1 & L2 & L3 & L4 & L5 & L6 & L7 --> Libs
    NODE --> SCENE
    DN --> VOLNODE
    L6 --> CPR
    L7 --> CPR
    SUP -.-> IO & GEO & REG & REN
```

## 2. Core modules and responsibilities

### 2.1 Support libraries (`Extensions/DentalCore/Libraries/`)

All libraries are built with `SlicerMacroBuildModuleLogic` (verified:
`Libraries/DentalSupport/CMakeLists.txt` uses
`SlicerMacroBuildModuleLogic(NAME DentalSupport)`), and export macros follow
the `VTK_DENTAL<NAME>_EXPORT` convention.

| Library | Key classes | Responsibility |
|---|---|---|
| **DentalSupport** | `vtkDentalCoordinateService`, `vtkDentalAtomicFileWriter`, `vtkDentalJsonFileIO`, `vtkDentalJsonFields.h` (header-only) | Coordinate transforms (IJK↔LPS↔RAS), crash-safe atomic file writes, flat-JSON helpers |
| **DentalIO** | `vtkDentalScanReader`, `vtkDentalCaseStore` | Mesh import (STL/PLY/OBJ) with unit confirmation; versioned case manifest store |
| **DentalCPR** | `vtkDentalArchSampler`, `vtkDentalCPRReconstructor` | Catmull-Rom dental arch spline sampling; curved-planar-reformat volume reconstruction |
| **DentalGeometry** | `vtkDentalClearance` | Implant–nerve clearance evaluation (point/segment distance, segment intersection) |
| **DentalRegistration** | `vtkDentalScanRegistration` | Landmark (Kabsch) + ICP scan registration with undo |
| **DentalRendering** | `vtkDentalVolumeController` | Volume window/level presets, ROI bounds, clipping planes, VRAM estimation |

### 2.2 Loadable modules (`Extensions/DentalCore/Modules/Loadable/`)

Each module has `Logic/` (a `vtkSlicer*ModuleLogic` subclass); only DentalViewer
also has `MRML/` (custom node + display node) and `qt/` (custom module widget).

| Module | Logic class | Responsibility | Status |
|---|---|---|---|
| **DentalViewer** | `vtkSlicerDentalViewerModuleLogic` | Slice axis selection, crosshair, slab, zoom, window/level defaults | Skeleton — stores state, no renderer wiring |
| **DentalDICOM** | `vtkSlicerDentalDICOMModuleLogic` | DICOM series validation (`SliceInfo`, `Finding`, `ValidateSeries`) | Implemented validation logic |
| **DentalMeasurement** | `vtkSlicerDentalMeasurementModuleLogic` | Polyline length, angle, polygon area (Newell), point-segment distance | Implemented math |
| **DentalSegmentation** | `vtkSlicerDentalSegmentationModuleLogic` | Threshold segmentation, sphere region edit, surface extraction, mask save/load | Implemented |
| **DentalNerve** | `vtkSlicerDentalNerveModuleLogic` | Nerve pathway editing (`PathPoint`), length, projection, atomic save/load | Implemented |
| **DentalImplant** | `vtkSlicerDentalImplantModuleLogic`, `vtkSlicerDentalImplantPlacementController`, `vtkSlicerDentalImplantPlanningReport` | Implant catalog validation, placement transform, bounded undo stack, planning report | Implemented |
| **DentalPanorama** | `vtkSlicerDentalPanoramaModuleLogic` | Arch-curve pixel→ray unprojection for panoramic reconstruction | Implemented (ray valid flag) |

### 2.3 Scripted module

- `Extensions/DentalCore/Modules/Scripted/Home/Home.py` — Slicer scripted module
  registering the DentalViewer module category entry points.

### 2.4 Application layer (`Applications/TimStudioDental3DApp/`)

- `Main.cxx` — uses `qSlicerApplicationHelper::preInitializeApplication` /
  `postInitializeApplication`; sets organization/app name.
- `qTimStudioDental3DAppMainWindow` — subclass of `qSlicerMainWindow`; adds an
  "About TimStudio Dental 3D" action.
- `qAppStyle : qSlicerStyle` — application visual style.

### 2.5 Tools (outside the app build)

- `Tools/LegacyCaseConverter/` — `vtkLegacyCaseReader` (read-only;
  `HasFormatSpecification()` currently returns `false` pending the legacy format
  specification, tasks T001/T007) and `vtkLegacyCaseConverter` (fixed conversion
  order measurements→arch→implant→mesh→segmentation; refuses "complete" on any
  failure). Built only with `BUILD_LEGACY_CONVERTER=ON` (default `OFF`).

## 3. Data flow

1. **Ingestion**: DICOM series validated by `vtkSlicerDentalDICOMModuleLogic`
   (`SliceInfo`, findings) → Slicer loads the volume into a `vtkMRMLScalarVolumeNode`
   (via Slicer's DICOM plugin stack — **[ASSUMPTION]**: the extension itself does
   not load pixels; it only validates).
2. **Case persistence**: `vtkDentalCaseStore` writes a versioned JSON manifest
   (`formatVersion=1`, per-case `transformRAS` as 16 doubles) through
   `vtkDentalAtomicFileWriter` (tmp → verify → rename).
3. **Analysis**: CPR reconstruction consumes `vtkImageData` + arch sampler;
   clearance consumes implant/reference point sets; registration consumes
   moving/fixed point sets. All operate on plain VTK data structures, not MRML.
4. **Presentation**: MRML scene (`vtkMRMLDentalViewerNode` +
   `vtkMRMLDentalViewerDisplayNode`) drives the Qt module widget; the widget
   binds checkboxes/spinboxes to display-node attributes.

## 4. Threading model

- **Verified**: no threading primitives (`std::thread`, `QThread`,
  `vtkMultiThreader`) are used anywhere in `Extensions/` or `Applications/`.
- All classes follow the standard VTK object convention: **not thread-safe**,
  intended for single (main/UI) thread use. MRML scene changes must be dispatched
  through `vtkMRMLScene::StartStateTransaction`/`EndStateTransaction` when done
  off the interaction thread (Slicer platform convention — **[ASSUMPTION]**, not
  exercised in this repo's code).
- Python (Slicer scripting) runs on the main thread under PythonQt/GIL.

## 5. Diagrams

- High-level architecture: [diagrams/architecture.mmd](diagrams/architecture.mmd)
- Class hierarchy: [diagrams/class-hierarchy.mmd](diagrams/class-hierarchy.mmd)
- Rendering pipeline: [diagrams/rendering-pipeline.mmd](diagrams/rendering-pipeline.mmd)