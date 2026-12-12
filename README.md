![ReShade Game Shader Injector](assets/banner.png)

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows-0078D6.svg)](https://www.microsoft.com/windows)
[![Language](https://img.shields.io/badge/language-C%2B%2B-blue.svg)](https://isocpp.org/)

**ReShade is a Windows graphics injector for games and video applications.** It provides real-time post-processing, a custom shader language, access to frame color and depth data, and an API for extending the runtime with add-ons. The project is free and open-source.

## Installation

**Download the Windows application**

1. Open the repository's [Releases](../../releases) page.
2. Download the latest release archive **`ReShade Game Shader Injector 4.3.7.zip`**.
3. Extract the archive into a folder of your choice.
4. Keep **`ReShade Game Shader Injector 4.3.7.exe`** and `libvlc.dll` together in that folder.
5. Double-click **`ReShade Game Shader Injector 4.3.7.exe`** to launch the application.


## Features

- **Real-time post-processing:** Apply custom visual effects to supported games and graphics applications while they render.
- **Custom shader language:** Write effects using ReShade FX, a C-like language with shader-specific syntax and preprocessing.
- **Frame color and depth access:** Use available rendering data to create effects such as ambient occlusion, depth of field, and color correction.
- **Graphics API support:** Integrate with Direct3D 9, Direct3D 11, Direct3D 12, OpenGL, and Vulkan rendering environments.
- **Add-on API:** Extend runtime functionality and interact with supported application events through native add-on DLLs.
- **Shader compilation:** Compile ReShade FX effects using the included shader compiler independently of the runtime.
- **Effect management:** Load, configure, and organize post-processing effects through the in-game interface.

## Overview

![Features](assets/features.png)

ReShade operates between a graphics application and its rendering interface. It makes rendering information available to post-processing effects and provides the runtime needed to compile, load, and apply shaders.

The project also contains reusable components for developers building graphics tools. The shader compiler can be integrated into other C++ applications without requiring the complete injector runtime.

## Usage

1. Install ReShade for a supported Windows game or graphics application.
2. Select the graphics API used by the target application when prompted.
3. Start the application and open the ReShade overlay.
4. Load available shader effects and enable the effects you want to use.
5. Adjust effect parameters through the interface.
6. Save your effect configuration as a preset for later use.

Available depth information depends on the application, graphics API, and rendering configuration. Some effects require a functioning depth buffer.

## Supported graphics APIs

ReShade works with several graphics interfaces used by Windows games and rendering applications.

| API | Description |
|---|---|
| Direct3D 9 | Legacy DirectX rendering |
| Direct3D 11 | Modern DirectX 11 rendering |
| Direct3D 12 | DirectX 12 rendering |
| OpenGL | Cross-vendor graphics interface |
| Vulkan | Explicit graphics API |

Shader development supports HLSL- and GLSL-related concepts through the ReShade FX language and its compilation pipeline. SPIR-V is also relevant to supported shader compilation and graphics workflows.

## Developer integration

The source includes a standalone ReShade FX compiler that can be incorporated into other C++ projects.

The effect compiler implementation is organized into reusable source files. Projects interested in integrating it can use the `source/effect_*.*` files and refer to the `tools/fxc.cpp` example for compiler usage.

Native add-ons can use the ReShade API to register callbacks and extend runtime behavior. The API reference provides the starting point for implementing these extensions.

## Security

ReShade loads native code into the graphics application where it is installed. Add-ons are DLL files and should only be obtained from sources you trust. Shader effects and presets should also be reviewed before use. Report security issues through the project's appropriate private reporting channel rather than publishing sensitive exploit details.

## License

MIT.