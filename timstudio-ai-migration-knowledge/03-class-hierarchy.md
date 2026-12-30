# 03 — Class Hierarchy

All 28 public classes, verified from headers under
`Extensions/DentalCore` and `Applications/TimStudioDental3DApp`.

```mermaid
classDiagram
    direction TB

    class vtkObject { +New() +Register(_pb) +UnRegister(_pb) }
    class vtkMRMLNode { }
    class vtkMRMLDisplayNode { }
    class qSlicerMainWindow { }
    class qSlicerStyle { }
    class qSlicerModuleModuleWidget { }

    %% DentalSupport
    class vtkDentalCoordinateService
    class vtkDentalAtomicFileWriter
    class vtkDentalJsonFileIO

    %% DentalIO
    class vtkDentalScanReader
    class vtkDentalCaseStore

    %% DentalCPR
    class vtkDentalArchSampler
    class vtkDentalCPRReconstructor

    %% DentalGeometry
    class vtkDentalClearance

    %% DentalRegistration
    class vtkDentalScanRegistration

    %% DentalRendering
    class vtkDentalVolumeController

    %% Module logic
    class vtkSlicerDentalViewerModuleLogic
    class vtkSlicerDentalDICOMModuleLogic
    class vtkSlicerDentalMeasurementModuleLogic
    class vtkSlicerDentalSegmentationModuleLogic
    class vtkSlicerDentalNerveModuleLogic
    class vtkSlicerDentalImplantModuleLogic
    class vtkSlicerDentalImplantPlacementController
    class vtkSlicerDentalImplantPlanningReport
    class vtkSlicerDentalPanoramaModuleLogic

    %% MRML
    class vtkMRMLDentalViewerNode
    class vtkMRMLDentalViewerDisplayNode

    %% Qt
    class qSlicerDentalViewerModuleWidget
    class qTimStudioDental3DAppMainWindow
    class qAppStyle

    %% Tools (no inheritance)
    class vtkLegacyCaseReader
    class vtkLegacyCaseConverter

    vtkObject <|-- vtkDentalCoordinateService
    vtkObject <|-- vtkDentalAtomicFileWriter
    vtkObject <|-- vtkDentalJsonFileIO
    vtkObject <|-- vtkDentalScanReader
    vtkObject <|-- vtkDentalCaseStore
    vtkObject <|-- vtkDentalArchSampler
    vtkObject <|-- vtkDentalCPRReconstructor
    vtkObject <|-- vtkDentalClearance
    vtkObject <|-- vtkDentalScanRegistration
    vtkObject <|-- vtkDentalVolumeController
    vtkObject <|-- vtkSlicerDentalViewerModuleLogic
    vtkObject <|-- vtkSlicerDentalDICOMModuleLogic
    vtkObject <|-- vtkSlicerDentalMeasurementModuleLogic
    vtkObject <|-- vtkSlicerDentalSegmentationModuleLogic
    vtkObject <|-- vtkSlicerDentalNerveModuleLogic
    vtkObject <|-- vtkSlicerDentalImplantModuleLogic
    vtkObject <|-- vtkSlicerDentalImplantPlacementController
    vtkObject <|-- vtkSlicerDentalImplantPlanningReport
    vtkObject <|-- vtkSlicerDentalPanoramaModuleLogic
    vtkObject <|-- vtkLegacyCaseReader
    vtkObject <|-- vtkLegacyCaseConverter
    vtkMRMLNode <|-- vtkMRMLDentalViewerNode
    vtkMRMLDisplayNode <|-- vtkMRMLDentalViewerDisplayNode
    qSlicerModuleModuleWidget <|-- qSlicerDentalViewerModuleWidget
    qSlicerMainWindow <|-- qTimStudioDental3DAppMainWindow
    qSlicerStyle <|-- qAppStyle
```

## Plain-language hierarchy

### Plain VTK objects (root `vtkObject`)
- **DentalSupport**: `vtkDentalCoordinateService`, `vtkDentalAtomicFileWriter`, `vtkDentalJsonFileIO`
- **DentalIO**: `vtkDentalScanReader`, `vtkDentalCaseStore`
- **DentalCPR**: `vtkDentalArchSampler`, `vtkDentalCPRReconstructor`
- **DentalGeometry**: `vtkDentalClearance`
- **DentalRegistration**: `vtkDentalScanRegistration`
- **DentalRendering**: `vtkDentalVolumeController`
- **Module logic**: `vtkSlicerDentalViewerModuleLogic`, `vtkSlicerDentalDICOMModuleLogic`, `vtkSlicerDentalMeasurementModuleLogic`, `vtkSlicerDentalSegmentationModuleLogic`, `vtkSlicerDentalNerveModuleLogic`, `vtkSlicerDentalImplantModuleLogic`, `vtkSlicerDentalImplantPlacementController`, `vtkSlicerDentalImplantPlanningReport`, `vtkSlicerDentalPanoramaModuleLogic`

### MRML nodes
- `vtkMRMLDentalViewerNode` : `vtkMRMLNode` (custom scene node, XML-serialized)
- `vtkMRMLDentalViewerDisplayNode` : `vtkMRMLDisplayNode` (display properties,
  e.g. `ShowArchOverlay`, `ShowNervePath`, overlay opacity clamped [0,1])

### Qt widgets
- `qSlicerDentalViewerModuleWidget` : `qSlicerModuleModuleWidget`
- `qTimStudioDental3DAppMainWindow` : `qSlicerMainWindow`
- `qAppStyle` : `qSlicerStyle`

### Tools (vtkObject-derived, optional build)
- `vtkLegacyCaseReader`, `vtkLegacyCaseConverter` — both derive from `vtkObject`
  (verified: `Tools/LegacyCaseConverter/vtkLegacyCaseReader.h`,
  `vtkLegacyCaseConverter.h`), but carry no export macro and are built only when
  `BUILD_LEGACY_CONVERTER=ON` (default `OFF`).

### Header-only (no class)
- `vtkDentalJsonFields.h` — namespace of inline JSON field-extraction helpers.

See [diagrams/class-hierarchy.mmd](diagrams/class-hierarchy.mmd) for the rendered
diagram.