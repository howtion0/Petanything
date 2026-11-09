# Work Log

Date: 2026-06-17

## Summary

Set up the local Live2D model viewer and completed the missing Native SDK runtime setup for this workspace.

## Completed

1. Analyzed the Cubism Native Framework source layout.
   - Main framework path: `CubismNativeFramework-5-r.5`
   - Key modules reviewed: `Model`, `Motion`, `Physics`, `Rendering`, `Utils`, `Id`, `Math`

2. Found two local model folders.
   - `live2d模型网上的开源的/ATRI`
   - `live2d模型网上的开源的/lian`

3. Built a local Web viewer for quick model validation.
   - Added `viewer/index.html`
   - Added `viewer/main.js`
   - Added `viewer/styles.css`
   - Copied runtime model assets into:
     - `viewer/models/atri`
     - `viewer/models/lian`

4. Verified Web viewer rendering.
   - ATRI renders correctly.
   - lian renders correctly.
   - Local URL:
     - `http://127.0.0.1:8000/viewer/`

5. Downloaded official Live2D Cubism SDK for Native R5 runtime package.
   - Source: official Live2D SDK download endpoint
   - Package saved to:
     - `../_downloads/CubismSdkForNative-5-r.5.zip`

6. Extracted official `Core` runtime.
   - Installed to:
     - `../Core`
   - Important files now available:
     - `../Core/include/Live2DCubismCore.h`
     - `../Core/lib/linux/x86_64/libLive2DCubismCore.a`
     - `../Core/dll/linux/x86_64/libLive2DCubismCore.so`

7. Installed Linux build dependencies through `apt`.
   - `pkg-config`
   - `libglew-dev`
   - `libgl1-mesa-dev`
   - `libglu1-mesa-dev`

8. Verified Native Framework build with OpenGL backend.
   - Configure command:

     ```bash
     cmake -S . -B build-core-check \
       -DFRAMEWORK_SOURCE=OpenGL \
       -DFRAMEWORK_DEFINITIOINS=CSM_TARGET_LINUX_GL \
       -DCMAKE_BUILD_TYPE=Release
     ```

   - Build command:

     ```bash
     cmake --build build-core-check -j2
     ```

   - Result:
     - Build passed.
     - Output:
       - `build-core-check/libFramework.a`

## Notes

- The official Cubism Core is proprietary and is not included in the GitHub framework repository. It was added from the official Native SDK package.
- The current repository now has enough runtime/build dependencies to compile the Framework static library on Linux with the OpenGL backend.
- A complete native executable still needs an application/sample layer: window creation, OpenGL context, texture loading, model loading loop, input handling, and renderer integration.

## Next Possible Step

Create a small native Linux OpenGL viewer that links:

- `build-core-check/libFramework.a`
- `../Core/lib/linux/x86_64/libLive2DCubismCore.a`
- OpenGL / GLEW / GLFW or SDL2

Then load:

- `live2d模型网上的开源的/ATRI/ATRI.model3.json`
- `live2d模型网上的开源的/lian/lian0.model3.json`

## Follow-up Completed

Date: 2026-06-17

1. Extracted official Native SDK OpenGL sample sources from:
   - `_downloads/CubismSdkForNative-5-r.5.zip`

2. Installed missing Linux OpenGL sample dependencies:
   - `libglfw3-dev`
   - `libxrandr-dev`
   - `libxinerama-dev`
   - `libxcursor-dev`
   - `libxi-dev`
   - `wayland-protocols`
   - `extra-cmake-modules`

3. Switched Kali apt source to Aliyun mirror:
   - `https://mirrors.aliyun.com/kali`
   - Backed up original `/etc/apt/sources.list`
   - Added `/etc/apt/apt.conf.d/99disable-contents-index` to avoid slow Contents index downloads.

4. Built the official OpenGL minimum native sample successfully:

   ```bash
   cmake -S _downloads/CubismSdkForNative-5-r.5/Samples/OpenGL/Demo/proj.linux.cmake \
     -B _downloads/CubismSdkForNative-5-r.5/Samples/OpenGL/Demo/proj.linux.cmake/build \
     -DCSM_MINIMUM_DEMO=ON \
     -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
     -DGLFW_BUILD_WAYLAND=OFF \
     -DGLFW_BUILD_X11=ON \
     -DBUILD_SHARED_LIBS=OFF

   cmake --build _downloads/CubismSdkForNative-5-r.5/Samples/OpenGL/Demo/proj.linux.cmake/build -j2
   ```

5. Patched the locally downloaded GLEW CMake file to avoid building the shared `glew` target when `BUILD_SHARED_LIBS=OFF`.
   - Reason: the current mounted filesystem rejected shared-library symlink creation.
   - Static `glew_s` is enough for the sample.

6. Added local model support to the OpenGL minimum sample:
   - Default model is now `ATRI`.
   - `./Demo ATRI` loads `Resources/ATRI/ATRI.model3.json`.
   - `./Demo lian` loads `Resources/lian/lian0.model3.json`.

7. Copied local models into the sample resources:
   - `_downloads/CubismSdkForNative-5-r.5/Samples/Resources/ATRI`
   - `_downloads/CubismSdkForNative-5-r.5/Samples/Resources/lian`

8. Verified both native launches with timeout smoke tests:

   ```bash
   cd _downloads/CubismSdkForNative-5-r.5/Samples/OpenGL/Demo/proj.linux.cmake/build/bin/Demo
   timeout 5s ./Demo ATRI
   timeout 5s ./Demo lian
   ```

   Both tests loaded Cubism Core, `.model3.json`, `.moc3`, and physics files, then entered the render loop until `timeout` ended the process.

## Current Native OpenGL Output

Executable:

```text
_downloads/CubismSdkForNative-5-r.5/Samples/OpenGL/Demo/proj.linux.cmake/build/bin/Demo/Demo
```

Run:

```bash
cd _downloads/CubismSdkForNative-5-r.5/Samples/OpenGL/Demo/proj.linux.cmake/build/bin/Demo
./Demo ATRI
./Demo lian
```
