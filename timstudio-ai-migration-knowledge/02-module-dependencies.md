# 02 — Module Dependencies

Verified from CMakeLists.txt files under `Extensions/DentalCore` and the superbuild
root `D:\TimStudio\CMakeLists.txt`.

## 1. Build-time dependency graph

```mermaid
flowchart LR
    SLICER["Slicer 5.12.4 core<br/>(MRML, VTK, CTK, Qt)"]
    SUP["DentalSupport<br/>(vtkDentalSupport)"]
    IO["DentalIO<br/>(vtkDentalIO)"]
    CPR["DentalCPR<br/>(vtkDentalCPR)"]
    GEO["DentalGeometry<br/>(vtkDentalGeometry)"]
    REG["DentalRegistration<br/>(vtkDentalRegistration)"]
    REN["DentalRendering<br/>(vtkDentalRendering)"]
    MV["DentalViewer (MRML + qt + Logic)"]
    MD["DentalDICOM"]
    MEA["DentalMeasurement"]
    SEG["DentalSegmentation"]
    NER["DentalNerve"]
    IMP["DentalImplant"]
    PAN["DentalPanorama"]
    HOME["Home (scripted)"]
    APP["TimStudioDental3DApp"]
    CONV["LegacyCaseConverter<br/>(optional, OFF)"]

    SLICER --> SUP
    SUP --> IO
    SUP --> CPR
    SUP --> GEO
    SUP --> REG
    SUP --> REN
    SUP --> MV
    SUP --> MD
    SUP --> MEA
    SUP --> SEG
    SUP --> NER
    SUP --> IMP
    SUP --> PAN
    CPR --> IMP
    CPR --> PAN
    MV --> APP
    IO --> CONV
    GEO --> CONV
```

Notes (verified where cited):

- Every library is built via `SlicerMacroBuildModuleLogic` and links Slicer's
  MRML/Core libraries; DentalSupport additionally links DCMTK-independent code
  only (no DCMTK linkage found in its CMakeLists — it is pure VTK/JSON).
- `vtkSlicerDentalImplantModuleLogic` and `vtkSlicerDentalPanoramaModuleLogic`
  consume `vtkDentalArchSampler` / CPR types (CPR dependency).
- `vtkLegacyCaseConverter` depends on `vtkDentalIO` + `vtkDentalGeometry`
  (converter source includes); only built with `BUILD_LEGACY_CONVERTER=ON`.

## 2. Include prefixes and link libraries

| Component | CMake target | Include prefix | Export macro |
|---|---|---|---|
| DentalSupport | `vtkDentalSupport` | `vtkDentalSupport` | `VTK_DENTAL_SUPPORT_EXPORT` |
| DentalIO | `vtkDentalIO` | `vtkDentalIO` | `VTK_DENTALIO_EXPORT` |
| DentalCPR | `vtkDentalCPR` | `vtkDentalCPR` | `VTK_DENTALCPR_EXPORT` |
| DentalGeometry | `vtkDentalGeometry` | `vtkDentalGeometry` | `VTK_DENTALGEOMETRY_EXPORT` |
| DentalRegistration | `vtkDentalRegistration` | `vtkDentalRegistration` | `VTK_DENTALREGISTRATION_EXPORT` |
| DentalRendering | `vtkDentalRendering` | `vtkDentalRendering` | `VTK_DENTALRENDERING_EXPORT` |
| DentalViewer MRML | `vtkSlicerDentalViewerModuleMRML` | `vtkSlicerDentalViewerModuleMRML` | via Slicer MRML macro |
| DentalViewer qt | `qSlicerDentalViewerModuleQT` | `qSlicerDentalViewerModule` | via `SlicerMacroBuildModuleQtLibrary` |

## 3. Recommended build order

1. Slicer superbuild project (downloads/configures/builds Slicer) — root
   `CMakeLists.txt`.
2. `DentalCore` extensions configure against installed Slicer:
   Libraries first (Support → IO/CPR/Geometry/Registration/Rendering), then
   modules, then application.
3. Optional: `Tools/LegacyCaseConverter` (`BUILD_LEGACY_CONVERTER=ON`).

## 4. Runtime dependencies

- Slicer installation tree (Qt 5.15.2 plugins, PythonQt, VTK rendering DLLs).
- No Open Inventor runtime — enforced by `Packaging/CheckNoOpenInventor.cmake`
  (release gate that fails packaging if Open Inventor files are found).
- No external databases; persistence is JSON + VTK binary files on disk.