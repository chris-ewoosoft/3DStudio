# Build and package TimStudio Dental 3D on Windows

This repository builds a custom Slicer application from source. The build is
CPU-, disk-, and network-intensive: upstream estimates about 15 GB for a
Release Slicer build and several hours on a desktop. The current development
machine has an SSD available for the binary tree.

## Prerequisites

- Windows x64.
- Visual Studio 2022 Build Tools with **Desktop development with C++**, the
  MSVC x64 toolset, and a Windows 10 SDK.
- CMake 3.28 or newer, Git, and Ninja are installed with the current toolchain.
- Qt 5.15.2, MSVC 2019 64-bit. Slicer 5.12.4 documents this Qt configuration.
  WebEngine support is explicitly disabled in this initial desktop viewer
  because it is not part of the planned workflows and is not installed on the
  checked machine.
- Network access to GitHub and the dependency download hosts used by Slicer.
- NSIS 3 or newer only when building the Windows installer.

Qt's existing local installation is discovered through `LOCALAPPDATA` by the
provided preset. If Qt is installed elsewhere, edit the local
`CMakeUserPresets.json` or override `Qt5_DIR`; do not commit a machine-specific
path to `CMakePresets.json`.

## Configure and build

Use an unused drive letter to map the binary tree to a short path. This avoids
MSBuild's 260-character intermediate-file limit in deeply nested Slicer
modules. Open PowerShell and run configure and build in one `cmd` process so
the Visual Studio environment is preserved:

```powershell
subst S: E:\TimStudio-build
& $env:ComSpec /c 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul && cmake --preset windows-msvc-release -S D:\TimStudio -B S:\ && cmake --build S:\ --config Release --parallel 4'
subst S: /d
```

The build tree is kept on the SSD and outside the source checkout; `S:` is only
a short alias for `E:\TimStudio-build`. The preset pins the generator, x64
architecture, Release configuration, and local Qt package location. Do not
reuse a build tree after changing Slicer, Qt, the compiler, or generator;
configure a clean build directory instead.

If a later workflow needs embedded web views, install the matching Qt 5.15.2
MSVC 2019 WebEngine component, enable `Slicer_BUILD_WEBENGINE_SUPPORT`, and
reconfigure in a clean build directory. Do not switch Qt/compiler versions as
a workaround.

The application and launcher are emitted under the Slicer build/install tree
inside `E:\TimStudio-build`. Use the generated launcher, not the application
executable directly, so the bundled runtime paths are configured correctly.

## Create an installer

After a successful Release build, install NSIS 3 or newer, reconfigure if
necessary, then build Slicer's package target:

```powershell
cmake --build E:\TimStudio-build\Slicer-build --config Release --target PACKAGE
```

Installer output and actual package metadata depend on the pinned Slicer
CPack configuration. Verify the installer on a clean Windows x64 machine
without Visual Studio, Open Inventor, or a separately installed Qt before
claiming standalone deployment.

## Validated host environment

The host used for the initial scaffold has Visual Studio 2022 Build Tools, MSVC 19.44, Windows SDK 10.0.26100.0,
CMake 3.31.6, Qt 5.15.2 MSVC 2019 x64, and Python 3.12.10. A standalone Qt
Widgets program compiled, linked, and ran. The Slicer SuperBuild, generated
application, and installer have not yet been validated on this host.
