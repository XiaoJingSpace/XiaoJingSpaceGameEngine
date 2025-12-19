# Bullet Physics Setup Guide

This guide explains how to set up Bullet Physics 3 for the engine.

## Requirements

- CMake 3.15 or later
- C++17 compatible compiler
- Git (for submodule method)

## Method 1: Git Submodule (Recommended)

This is the recommended method as it ensures version consistency and makes updates easier.

### Step 1: Add Bullet Physics as Submodule

```bash
cd /path/to/XiaoJingSpaceGameEngine
git submodule add https://github.com/bulletphysics/bullet3.git ThirdParty/bullet3
git submodule update --init --recursive
```

### Step 2: Verify Installation

Check that the Bullet Physics directory exists:

```bash
ls ThirdParty/bullet3/
```

You should see directories like `src/`, `examples/`, and `CMakeLists.txt`.

### Step 3: Build

Build the engine normally. Bullet Physics will be automatically built:

```bash
cmake -B build -S .
cmake --build build
```

## Method 2: Manual Download

If you prefer not to use git submodules:

### Step 1: Download Bullet Physics

1. Visit: https://github.com/bulletphysics/bullet3
2. Download the latest release (3.25 or later) or clone the repository
3. Extract/clone to `ThirdParty/bullet3/`

### Step 2: Verify Structure

Ensure the directory structure looks like:

```
ThirdParty/bullet3/
├── src/
│   ├── BulletCollision/
│   ├── BulletDynamics/
│   ├── Bullet3Common/
│   └── LinearMath/
├── examples/
├── CMakeLists.txt
└── ...
```

### Step 3: Build

Build the engine normally:

```bash
cmake -B build -S .
cmake --build build
```

## Configuration

Bullet Physics is configured with the following settings:

- **Double Precision**: Enabled (`USE_DOUBLE_PRECISION=ON`)
- **Build Type**: Static libraries (`BUILD_SHARED_LIBS=OFF`)
- **Demos/Examples**: Disabled (`BUILD_BULLET2_DEMOS=OFF`)
- **Extras**: Disabled (`BUILD_EXTRAS=OFF`)
- **Unit Tests**: Disabled (`BUILD_UNIT_TESTS=OFF`)

These settings are automatically applied in `ThirdParty/CMakeLists.txt`.

## Verification

After building, verify that Bullet Physics is linked:

1. Check CMake output for:
   ```
   Found Bullet Physics at: ...
   Bullet Physics configured with double precision mode
   ```

2. Check that physics libraries are built:
   - Windows: `build/lib/bullet3_build/lib/Release/` should contain `.lib` files
   - Linux/macOS: `build/lib/bullet3_build/lib/` should contain `.a` files

3. Verify physics system compiles:
   ```
   Physics system linked with Bullet Physics
   ```

## Troubleshooting

### Bullet Physics Not Found

**Error**: `Bullet Physics not found at ...`

**Solution**:
1. Verify `ThirdParty/bullet3/` exists
2. Verify `ThirdParty/bullet3/CMakeLists.txt` exists
3. If using submodule, run: `git submodule update --init --recursive`

### Build Errors

**Error**: Compilation errors related to Bullet headers

**Solution**:
1. Ensure Bullet Physics is built before the physics system
2. Check that `BULLET_INCLUDE_DIRS` is correctly set
3. Clean and rebuild: `rm -rf build && cmake -B build -S . && cmake --build build`

### Double Precision Not Working

**Error**: Physics calculations use float instead of double

**Solution**:
1. Verify `USE_DOUBLE_PRECISION=ON` in CMake cache
2. Check `ThirdParty/CMakeLists.txt` has `set(USE_DOUBLE_PRECISION ON CACHE BOOL "Use double precision" FORCE)`
3. Clean and reconfigure CMake

### Link Errors

**Error**: Undefined references to Bullet functions

**Solution**:
1. Verify Bullet libraries are built
2. Check `BULLET_LIBRARIES` variable contains all required libraries
3. Ensure `EnginePhysics` target links to `BULLET_LIBRARIES`

## Updating Bullet Physics

### If Using Submodule

```bash
cd ThirdParty/bullet3
git pull origin master
cd ../..
git submodule update --remote ThirdParty/bullet3
```

### If Using Manual Download

1. Download the latest version
2. Replace `ThirdParty/bullet3/` with the new version
3. Rebuild the engine

## Version Compatibility

- **Minimum Version**: Bullet Physics 3.25
- **Recommended**: Latest stable release
- **Tested Versions**: 3.25, 3.26

## Additional Resources

- Bullet Physics Documentation: https://pybullet.org/Bullet/BulletFull/index.html
- Bullet Physics GitHub: https://github.com/bulletphysics/bullet3
- Bullet Physics Forum: https://pybullet.org/Bullet/phpBB3/

## Notes

- Bullet Physics is built as static libraries to avoid DLL/SO dependency issues
- Double precision mode is required for the engine's coordinate system
- The physics system automatically detects if Bullet Physics is available via `BULLET_PHYSICS_AVAILABLE` macro
