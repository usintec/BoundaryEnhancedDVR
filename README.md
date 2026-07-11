# Boundary-Enhanced DVR
![alt text](image.png)
## Project Overview
![alt text](image-1.png)

`BoundaryEnhancedDVR` is a GPU-based volume rendering application for Windows that demonstrates boundary-enhanced direct volume rendering (DVR) using medical MRI and segmentation data stored in NIfTI format. The program loads 3D brain volumes, uploads them as 3D textures, computes a ray-marched image inside a cube proxy geometry, and renders four different fixed views in a 2x2 viewport grid.

The renderer is built on OpenGL and uses:
- `GLFW` for window creation and input handling
- `glad` for OpenGL function loading
- `GLM` for matrix and vector math
- `nifti_clib` for reading NIfTI medical image files

## Features

- Load and render 3D MRI volumes from `.nii` files
- Support for multiple input volumes:
  - T1ce MRI image
  - FLAIR MRI image
  - Segmentation volume
- Backface rendering pass for correct ray entry/exit computation
- Ray marching through the volume with early ray termination
- Semantic transfer function based on segmentation labels
- Boundary enhancement using gradient magnitude
- Optional Phong illumination and FLAIR blending
- Four simultaneous viewports to inspect the volume from multiple angles

## Included Assets

The repository includes sample data used by the application:

- `assets/BraTS20_Training_070_t1ce.nii`
- `assets/BraTS20_Training_070_flair.nii`
- `assets/BraTS20_Training_070_seg.nii`

Shader files used by the renderer are:

- `shaders/Volume.vert`
- `shaders/Volume.frag`
- `shaders/Backface.frag`

## Project Structure

- `src/` - C++ source files
- `include/` - header files for main modules
- `glad/` - OpenGL loader source and headers
- `assets/` - NIfTI volume data used at runtime
- `shaders/` - OpenGL shader programs
- `BoundaryEnhancedDVR.vcxproj` - Visual Studio project file
- `BoundaryEnhancedDVR.sln` - Visual Studio solution

## How It Works

### Main application flow (`src/main.cpp`)

1. Initialize GLFW and create a window.
2. Initialize OpenGL through `glad`.
3. Enable depth testing and alpha blending.
4. Load three NIfTI volumes using `NiftiLoader`:
   - T1ce volume (normalized)
   - FLAIR volume (normalized)
   - Segmentation volume (not normalized)
5. Upload each volume to a `VolumeTexture` as a 3D texture.
6. Create a cube proxy geometry via `MeshRenderer`.
7. Create a framebuffer and texture for the backface pass.
8. Render four viewports, each with:
   - a backface render pass to capture exit points
   - a volume rendering pass using `shaders/Volume.frag`
9. Swap buffers and poll GLFW events.

### Volume rendering technique

- The cube proxy geometry is drawn once per viewport.
- For each fragment, the shader uses the proxy-space position and backface texture to compute a ray through the volume.
- The fragment shader steps through the volume and accumulates color and opacity.
- The rendering combines semantic color, opacity, boundary enhancement, and optional illumination.

## Shader Behavior

### `shaders/Backface.frag`

- Writes the proxy geometry texture coordinate to the output color.
- This allows the main renderer to know the ray exit location for each pixel.

### `shaders/Volume.vert`

- Passes world-space, texture coordinates, and transformation matrices to the fragment stage.

### `shaders/Volume.frag`

- Performs ray marching over the 3D volume.
- Samples:
  - `volumeTex` for T1ce density
  - `flairTex` for FLAIR values
  - `labelTex` for semantic labels
- Computes gradient magnitude to extract boundary strength.
- Applies semantic colors and opacity depending on label values.
- Optionally blends FLAIR and applies Phong shading if enabled.
- Uses early alpha compositing for performance.

## Build Instructions

### Recommended environment

- Windows 10 or later
- Visual Studio 2022 or later with the "Desktop development with C++" workload
- OpenGL development libraries
- `GLFW`, `glad`, and `GLM`
- NIfTI C library (`nifti_clib`)

### Visual Studio build

1. Open `BoundaryEnhancedDVR.sln` in Visual Studio.
2. Select a build configuration:
   - `Debug|x64`
   - `Release|x64`
3. Ensure the following include paths exist and are valid in your local environment:
   - `include/`
   - `glad/include`
   - `glm` include path
   - NIfTI include path (`nifti1_io.h`)
4. Ensure the following library path and libraries are available:
   - `glfw3.lib`
   - system libraries (`kernel32.lib`, `user32.lib`, etc.)
5. Build the solution.

> Note: The provided `.vcxproj` references absolute paths from the original author environment. You may need to update those paths to match your local installation.

### Running the application

- After a successful build, run the generated executable.
- Make sure `assets/` and `shaders/` are available relative to the working directory.
- The app opens an OpenGL window and renders four views of the volume.

## Usage and Controls

Currently, this version does not expose interactive keyboard controls. It renders a fixed four-view layout with the following features enabled in the shader:

- boundary enhancement
- FLAIR blending
- illumination

To modify rendering behavior, change the `shader.setBool(...)` calls in `src/main.cpp`:

- `useBoundary`
- `useFlair`
- `useIllumination`

You can also add UI controls or keyboard event handling through GLFW to switch modes at runtime.

## Data and Volume Loading

### `NiftiLoader`

- Loads `.nii` files using `nifti_image_read`.
- Supports `DT_UINT8` and `DT_INT16` datatypes.
- Normalizes volume data to `[0,1]` when requested.
- `Segmentation` data is loaded with normalization disabled.

### `VolumeTexture`

- Creates a 3D OpenGL texture.
- Uses `GL_R32F` internal format and `GL_RED` for the data format.
- Configures linear filtering and clamp-to-edge wrapping.

## Extending the Project

Possible improvements include:

- adding run-time UI controls for rendering modes
- exposing transfer function parameters
- supporting additional NIfTI datatypes
- adding camera orbit or user-controlled navigation
- adding support for other volume datasets
- making `CMakeLists.txt` an actual build configuration

## Troubleshooting

- If the app fails to load NIfTI files, verify the `assets/` path and working directory.
- If shaders fail to compile, check the OpenGL context initialization and graphics driver support for GLSL 430.
- If the Visual Studio project has missing include paths, update the paths in `BoundaryEnhancedDVR.vcxproj` to your own local library locations.

## License

This repository does not include an explicit license file. Use the code according to your own judgement and the source permissions.
