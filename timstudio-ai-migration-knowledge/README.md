# TimStudio AI Migration Knowledge Package

Technical documentation package for migrating a dental 3D application from
**Open Inventor** to **TimStudio Dental 3D** (a 3D Slicer-based custom application
built on VTK / ITK / CTK / Qt / C++).

Generated from the `D:\TimStudio` repository (branch `main`). Every fact below is
traceable to a source file; assumptions are explicitly marked **[ASSUMPTION]**.

## Target system at a glance

| Property | Value |
|---|---|
| Product name | TimStudio Dental 3D (`TimStudioDental3D`) |
| Base platform | 3D Slicer v5.12.4 (pinned commit `4e21c19d8360242d88d6ca2490bf52400441b8e1`) |
| Rendering stack | VTK (OpenGL2), ITK, CTK, Qt 5.15.2 |
| Language standard | C++17 (`CMAKE_CXX_STANDARD 17`) |
| Compiler | MSVC 2022 (VS 2022 BuildTools), x64 |
| Python | 3.12.10 (via PythonQt, `Slicer_USE_PYTHONQT=ON`) |
| World coordinate system | RAS (mm) — Slicer/VTK convention |
| DICOM patient frame | LPS (mm) — DCMTK convention |
| Repo root | `D:\TimStudio` |

## Package contents

| File | Purpose |
|---|---|
| [01-architecture.md](01-architecture.md) | Overall architecture, modules, data flow, threading |
| [02-module-dependencies.md](02-module-dependencies.md) | Module dependency graph and build order |
| [03-class-hierarchy.md](03-class-hierarchy.md) | Class hierarchy of all public classes |
| [04-api-reference.md](04-api-reference.md) | Complete public API reference (28 classes) |
| [05-open-inventor-mapping.md](05-open-inventor-mapping.md) | Open Inventor → TimStudio mapping table |
| [06-code-examples.md](06-code-examples.md) | Verified code examples per task |
| [07-memory-lifecycle.md](07-memory-lifecycle.md) | Memory management and object lifecycle |
| [08-rendering-pipeline.md](08-rendering-pipeline.md) | Rendering pipeline and GPU resources |
| [09-geometry-data-model.md](09-geometry-data-model.md) | Geometry, coordinate systems, mesh data model |
| [10-build-integration.md](10-build-integration.md) | CMake configuration and verified build commands |
| [11-known-limitations.md](11-known-limitations.md) | Incomplete APIs, gaps, risks |
| [12-migration-recommendations.md](12-migration-recommendations.md) | Migration strategy, POC plan, top risks |
| `diagrams/*.mmd` | Mermaid diagrams (architecture, class hierarchy, rendering pipeline) |
| `api-index.json` | Machine-readable API index |

## Critical caveats for the migrating agent

1. **Many TimStudio Dental APIs are still skeletons.** The classes in
   `Extensions/DentalCore` are fully implemented as *policy/validation* logic
   (coordinate math, JSON persistence, measurement, registration), but the
   bindings that connect them to live Slicer MRML nodes and VTK renderers are
   **not wired yet** (e.g. `vtkDentalVolumeController` stores settings but does
   not touch `vtkMRMLVolumeRenderingDisplayNode`). See
   [11-known-limitations.md](11-known-limitations.md).
2. **There is no scene-graph API of its own.** TimStudio inherits Slicer's
   MRML scene graph (`vtkMRMLScene` + nodes + display nodes). Open Inventor
   `SoSeparator`/`SoGroup` concepts map to MRML nodes/folders, NOT to a direct
   1:1 API. See [05-open-inventor-mapping.md](05-open-inventor-mapping.md).
3. **The full superbuild has not yet completed a clean end-to-end build** at the
   time of writing (build attempt 11 was in progress). Build commands in
   [10-build-integration.md](10-build-integration.md) are verified against the
   CMake configuration; a full-package build confirmation should be re-checked.
4. **No Open Inventor code exists in this repository.** The only Open Inventor
   touchpoints are the legacy-case converter tool
   (`Tools/LegacyCaseConverter`, `BUILD_LEGACY_CONVERTER=OFF` by default) and the
   release gate `Packaging/CheckNoOpenInventor.cmake` that *forbids* Open
   Inventor runtime files. The Open Inventor mapping table therefore maps
   concepts onto **Slicer/VTK APIs available in the pinned Slicer tree**, marked
   with confidence levels.

## Summary statistics

See the bottom of [12-migration-recommendations.md](12-migration-recommendations.md)
for the required summary (class/method counts, mapping confidence counts, top
migration risks, recommended POC module).