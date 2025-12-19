# Basic Scene Example

This example demonstrates the basic usage of XiaoJingSpaceGameEngine.

## Overview

The BasicScene example shows how to:
- Initialize the engine
- Create a scene
- Create game objects (camera, light, cube)
- Set up basic components

## Building

To build this example, enable the `BUILD_EXAMPLES` CMake option:

```bash
mkdir build
cd build
cmake .. -DBUILD_EXAMPLES=ON
cmake --build .
```

The example executable will be built in `build/bin/`.

## Running

```bash
./build/bin/BasicSceneExample
```

## Code Structure

- `main.cpp`: Entry point, initializes the engine and runs the scene
- `BasicScene.h/cpp`: Scene implementation with example game objects
- `CMakeLists.txt`: Build configuration

## Notes

This is a basic example demonstrating the engine API. Some parts are placeholders that depend on the actual implementation of:
- GameObject creation API
- Component system API
- Transform API
- Camera, Light, and MeshRenderer components

Update the code as these APIs become available in the engine.
