# TimStudio Dental 3D

Windows x64 custom application scaffolded from the Kitware Slicer Custom App
template. This is a development prototype, not a clinically validated product.

## Current scope

- Branded application name and Qt main-window shell.
- Four-up Slicer workspace (axial, coronal, sagittal, and 3D).
- DICOM support inherited from the pinned Slicer source.
- Dental workflow modules are not implemented yet.

## Reproducible source dependencies

| Dependency | Revision |
|---|---|
| [SlicerCustomAppTemplate](https://github.com/KitwareMedical/SlicerCustomAppTemplate) | `1863e64fe2c622a4de8021b145de180a91d8de52` |
| [3D Slicer](https://github.com/Slicer/Slicer) | `v5.12.4` — `4e21c19d8360242d88d6ca2490bf52400441b8e1` |
| [SlicerCustomAppUtilities](https://github.com/KitwareMedical/SlicerCustomAppUtilities) | `1d984a2c9143e2617ff1ffa9d86c51e07dc6321e` |

SuperBuild retrieves these dependencies at the pinned revisions. Do not update
them independently; verify a complete build and application startup before
changing a pin.

## Build and package

See [Windows build instructions](BUILD_WINDOWS.md). The supported initial target
is a Release x64 build with Visual Studio 2022, CMake, and Qt 5.15.2.

## Licensing

The generated application sources retain the upstream template license and
notices. Review the licenses of Slicer, Qt, every extension, and any added
dependencies before redistributing a product build.
