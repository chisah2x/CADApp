# CADApp

CADApp is a small Windows C++ demonstration of three library-loading models:

- **Geometry** is a static library linked into `CADApp.exe`.
- **PMI** is a shared library linked implicitly. `PMI.dll` must be available beside the executable at startup.
- **Export** is a shared library loaded explicitly at runtime. The app looks for `Export.dll` beside the executable when it runs an export.

The export implementation writes illustrative placeholder content. The `.jt` output is not a valid JT model, and the `.stp` output is only a minimal empty STEP skeleton; neither should be treated as production CAD data.

## Requirements

- Windows
- CMake 3.15 or newer
- Visual Studio 2019 or newer with the C++ desktop workload (MSVC)

The PMI DLL exposes a C++ class interface, so the executable and DLL need a compatible MSVC ABI. The project intentionally rejects non-Windows and non-MSVC configurations.

## Build from a fresh directory

Run these commands in **PowerShell**, from the project root (the directory containing the top-level `CMakeLists.txt`). Use a Developer PowerShell for Visual Studio, or another shell where CMake can find the Visual Studio C++ tools.

1. **Optionally remove a previous build directory** if you want to start completely fresh:

   ```powershell
   if (Test-Path .\build) { Remove-Item .\build -Recurse -Force }
   ```

   This removes generated build files only; it does not remove project sources. Skip this step if you want to reuse the existing build configuration.

2. **Configure the project and generate build-system files:**

   ```powershell
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
   ```

   `-S .` tells CMake that the current directory is the source tree. `-B build` tells it to put generated files in `build` (and creates that directory if needed). `-G` selects the Visual Studio 2022 generator, and `-A x64` selects 64-bit Windows. This step reads the CMake files and generates the Visual Studio solution and project files; it does not compile the program.

3. **Compile and link the Release configuration:**

   ```powershell
   cmake --build build --config Release
   ```

   This asks CMake to build the generated project. Visual Studio uses a multi-configuration generator, so `--config Release` selects the Release configuration.

   For Visual Studio 2019, use `"Visual Studio 16 2019"` in step 2. The executable and runtime DLLs are placed together in `build\bin\Release\`; static and import libraries are under `build\lib\Release\`.

## Run

From the project root, run:

```powershell
& .\build\bin\Release\CADApp.exe .\build\bin\Release\CADModel
```

`&` is PowerShell's call operator, used here to launch the executable at the given path. The argument is the output base path (without an extension); the app appends `.jt` and `.stp`. The app prints the results of the geometry and PMI demonstrations, then attempts to load `Export.dll` and write:

- `build\bin\Release\CADModel.jt`
- `build\bin\Release\CADModel.stp`

The export base name is optional and defaults to `CADModel`. It is interpreted relative to the process's current working directory. To show command-line help:

```powershell
& .\build\bin\Release\CADApp.exe --help
```

The app prints the results of the geometry and PMI demonstrations, then attempts to load `Export.dll` and write:

- `build\bin\Release\CADModel.jt`
- `build\bin\Release\CADModel.stp`

The export base name is optional and defaults to `CADModel`. It is interpreted relative to the process's current working directory. To show command-line help:

```powershell
& .\build\bin\Release\CADApp.exe --help
```

The process returns `0` when both exports succeed, `2` when the core demonstrations complete but export is unavailable or fails, and a nonzero failure code for invalid arguments or a fatal application error. PMI is implicitly linked, so a missing `PMI.dll` prevents the application from starting; Export is optional at startup but required for successful file export.
