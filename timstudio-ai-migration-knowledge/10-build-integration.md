# 10 — Build and Integration

## 1. Toolchain (Verified)

| Component | Version / setting | Source |
|---|---|---|
| Compiler | MSVC 2022 (VS 2022 BuildTools), x64 | build environment used for attempts 1–11 |
| CMake | ≥ 3.28 | superbuild requirements |
| C++ standard | C++17 (`CMAKE_CXX_STANDARD 17`) | root `CMakeLists.txt` |
| Qt | 5.15.2 (bundled with Slicer) | Slicer 5.12.4 platform |
| Python | 3.12.10 via PythonQt (`Slicer_USE_PYTHONQT=ON`) | superbuild config |
| Slicer | v5.12.4, pinned `GIT_TAG 4e21c19d8360242d88d6ca2490bf52400441b8e1` | root `CMakeLists.txt` |
| Generator | Visual Studio 17 2022 x64 | superbuild config |

## 2. Superbuild layout (Verified: root `CMakeLists.txt`)

- `Slicer_EXTENSION_SOURCE_DIRS` includes:
  - `Applications/TimStudioDental3DApp`
  - `Extensions/DentalCore`
- The build downloads/builds Slicer into a separate tree, then configures the
  extensions against the installed Slicer package.
- `TimStudioInternalReleaseCheck` dependency at the end of the file invokes
  `Packaging/InternalRelease.cmake`, which runs
  `Packaging/CheckNoOpenInventor.cmake` (release gate forbidding Open Inventor
  runtime files in the package).

## 3. Extension build macros (Verified)

- Libraries (DentalSupport etc.): `SlicerMacroBuildModuleLogic(NAME <Lib>)` —
  produces `vtk<Lib>` targets with `VTK_<...>_EXPORT` macros.
- DentalViewer MRML: standard Slicer MRML macro (`vtkSlicerDentalViewerModuleMRML`).
- DentalViewer Qt: `SlicerMacroBuildModuleQtLibrary` in
  `Modules/Loadable/DentalViewer/qt/CMakeLists.txt` (line 19; fixed from the
  incorrect `SlicerMacroBuildModuleQT` in commit `6413a32`).
- Optional tool: `Tools/LegacyCaseConverter` behind `BUILD_LEGACY_CONVERTER`
  (default `OFF`).

## 4. Verified build commands (Windows)

The repo is built from a long-path-safe tree mapped with `subst`:

```powershell
# Map build tree to S: (avoids MSVC path-length issues)
subst S: E:\TimStudio-build

# Full build from VS developer environment (single cmd.exe process):
cmd /c "call ""C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"" >nul && cmake --build S:\ --config Release --parallel 4"
```

Targeted library build (after Slicer is built and installed):

```powershell
cmd /c "call vcvars64.bat >nul && cmake --build S:\DentalCore-build --config Release --target vtkDentalSupport vtkDentalIO vtkDentalCPR vtkDentalGeometry vtkDentalRegistration vtkDentalRendering"
```

Tests (6 registered ctest suites, Verified in CMake test registrations):
`vtkDentalAtomicFileWriterTest`, `vtkDentalCoordinateServiceTest`,
`vtkDentalClearanceTest`, `vtkDentalScanRegistrationTest`,
`vtkDentalCaseStoreTest`, `vtkDentalArchSamplerTest`.

```powershell
cmd /c "call vcvars64.bat >nul && ctest --test-dir S:\DentalCore-build -C Release --output-on-failure"
```

## 5. Include directories and link libraries

Consumers of the DentalCore libraries need:

- Include: `<Slicer-install>/lib/dose`-style layout is handled by Slicer's
  CMake package; from an extension you link e.g. `vtkDentalSupport`,
  `vtkDentalIO`, `vtkDentalCPR`, `vtkDentalGeometry`,
  `vtkDentalRegistration`, `vtkDentalRendering`, plus Slicer MRML libs for the
  nodes (`vtkSlicerDentalViewerModuleMRML`, `qSlicerDentalViewerModuleQT`).
- Export macros: `VTK_DENTAL_SUPPORT_EXPORT`, `VTK_DENTALIO_EXPORT`,
  `VTK_DENTALCPR_EXPORT`, `VTK_DENTALGEOMETRY_EXPORT`,
  `VTK_DENTALREGISTRATION_EXPORT`, `VTK_DENTALRENDERING_EXPORT`,
  `VTK_SLICER_DENTALVIEWER_MODULE_{MRML,LOGIC,QT}_EXPORT`,
  `Q_TIMSTUDIODENTAL3D_APP_EXPORT`.

## 6. Runtime dependencies

- Slicer installation tree (Qt 5.15.2 plugins, PythonQt, VTK OpenGL2 DLLs).
- **No Open Inventor runtime** — enforced by `Packaging/CheckNoOpenInventor.cmake`.
- No database; persistence = JSON manifests + VTK binary files.

## 7. Debug vs Release

- Multi-config VS generator; `--config Release|Debug|RelWithDebInfo` applies to
  all targets. Test expectations were written against Release.
- Packaging path: `Packaging/TimStudio.cmake` + `InternalRelease.cmake` define
  the internal release bundle (CPack-driven); the Open Inventor check runs as a
  release dependency.

## 8. Known build caveats

1. **Path length**: build from a short path (`S:` subst) — MSVC otherwise fails
   on deep Slicer include paths (observed during attempts 1–10).
2. **First configure is slow**: Slicer download + configure took >3 minutes even
   warm; full Slicer compile dominates the build.
3. **Full end-to-end build confirmation pending**: at documentation time, build
   attempt 11 (with the `SlicerMacroBuildModuleQtLibrary` fix) was still
   compiling. Re-verify with the commands above before shipping.