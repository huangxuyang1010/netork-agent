# Cross-Platform Build Configuration for Network Client Library

## macOS Build Configuration
```bash
# Build for macOS (Apple Silicon)
mkdir -p build-macos-arm64
cd build-macos-arm64
cmake -DCMAKE_OSX_ARCHITECTURES="arm64" ..
make

# Build for macOS (Intel)
mkdir -p build-macos-x86_64
cd build-macos-x86_64
cmake -DCMAKE_OSX_ARCHITECTURES="x86_64" ..
make
```

## iOS Build Configuration
```bash
# Build for iOS devices (ARM64)
mkdir -p build-ios-device
cd build-ios-device
cmake -DCMAKE_SYSTEM_NAME=iOS \
      -DCMAKE_OSX_ARCHITECTURES="arm64" \
      -DCMAKE_OSX_SYSROOT=iphoneos \
      -DIOS_PLATFORM=OS64 ..
make

# Build for iOS Simulator
mkdir -p build-ios-simulator
cd build-ios-simulator
cmake -DCMAKE_SYSTEM_NAME=iOS \
      -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" \
      -DCMAKE_OSX_SYSROOT=iphonesimulator \
      -DIOS_PLATFORM=SIMULATOR64 ..
make
```

## Android Build Configuration
```bash
# Build for Android ARM64
mkdir -p build-android-arm64
cd build-android-arm64
cmake -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
      -DANDROID_ABI=arm64-v8a \
      -DANDROID_NATIVE_API_LEVEL=21 \
      -DCMAKE_BUILD_TYPE=Release ..
make

# Build for Android x86_64
mkdir -p build-android-x86_64
cd build-android-x86_64
cmake -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
      -DANDROID_ABI=x86_64 \
      -DANDROID_NATIVE_API_LEVEL=21 \
      -DCMAKE_BUILD_TYPE=Release ..
make
```

## Windows Build Configuration (with MSVC)
```bash
# Build for Windows x64
mkdir build-windows-x64
cd build-windows-x64
cmake -G "Visual Studio 16 2019" -A x64 ..
cmake --build . --config Release
```

## Linux Build Configuration
```bash
# Build for Linux x86_64
mkdir build-linux-x86_64
cd build-linux-x86_64
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

## HarmonyOS Build Configuration
```bash
# Build for HarmonyOS (uses NDk-like build system)
# This would typically be integrated into the HarmonyOS build system
mkdir build-harmonyos
cd build-harmonyos
cmake -DCMAKE_TOOLCHAIN_FILE=$HARMONY_NDK/build/cmake/harmonyos.toolchain.cmake \
      -DHAP_ABIS="arm64-v8a" \
      -DCMAKE_BUILD_TYPE=Release ..
make
```

## Universal Build Scripts

### macOS Universal Binary (Apple Silicon + Intel)
```bash
#!/bin/bash
# build-universal-macos.sh

set -e

# Create build directories
mkdir -p build-macos-arm64 build-macos-x86_64

# Build for ARM64
echo "Building for ARM64..."
cd build-macos-arm64
cmake -DCMAKE_OSX_ARCHITECTURES="arm64" -DCMAKE_BUILD_TYPE=Release .. || exit 1
make -j$(nproc || sysctl -n hw.ncpu) || exit 1
cd ..

# Build for x86_64
echo "Building for x86_64..."
cd build-macos-x86_64
cmake -DCMAKE_OSX_ARCHITECTURES="x86_64" -DCMAKE_BUILD_TYPE=Release .. || exit 1
make -j$(nproc || sysctl -n hw.ncpu) || exit 1
cd ..

# Create universal binary
echo "Creating universal binary..."
mkdir -p dist/macos-universal
lipo -create \
    build-macos-arm64/libnetwork_client.a \
    build-macos-x86_64/libnetwork_client.a \
    -output dist/macos-universal/libnetwork_client.a

lipo -create \
    build-macos-arm64/netork_agent \
    build-macos-x86_64/netork_agent \
    -output dist/macos-universal/netork_agent

echo "Universal build completed!"
```

### Android Multi-ABI Build Script
```bash
#!/bin/bash
# build-android-multiabi.sh

set -e

ABIS=("arm64-v8a" "armeabi-v7a" "x86_64" "x86")

for abi in "${ABIS[@]}"; do
    echo "Building for $abi..."
    mkdir -p "build-android-$abi"
    cd "build-android-$abi"

    cmake -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
          -DANDROID_ABI="$abi" \
          -DANDROID_NATIVE_API_LEVEL=21 \
          -DCMAKE_BUILD_TYPE=Release .. || exit 1

    make -j$(nproc || sysctl -n hw.ncpu) || exit 1
    cd ..
done

# Package all ABIs
mkdir -p dist/android
for abi in "${ABIS[@]}"; do
    mkdir -p "dist/android/$abi"
    cp "build-android-$abi/libnetwork_client.a" "dist/android/$abi/"
done

echo "Android multi-ABI build completed!"
```

## Build Dependencies

The library depends on:
1. **libcpr** - C++ Requests library (dependency of libcurl)
2. **nlohmann/json** - JSON manipulation library
3. **Platform-specific networking libraries**

## CI/CD Pipeline Configuration

### GitHub Actions
```yaml
name: Cross-Platform Build
on: [push, pull_request]

jobs:
  build:
    strategy:
      matrix:
        os: [ubuntu-latest, macos-latest, windows-latest]

    runs-on: ${{ matrix.os }}

    steps:
    - uses: actions/checkout@v3
      with:
        submodules: recursive

    - name: Install dependencies
      run: |
        if [[ "$RUNNER_OS" == "Linux" ]]; then
          sudo apt-get update
          sudo apt-get install -y build-essential cmake libcurl4-openssl-dev
        elif [[ "$RUNNER_OS" == "macOS" ]]; then
          brew install cmake
        fi

    - name: Configure CMake
      run: cmake -B ${{github.workspace}}/build -DCMAKE_BUILD_TYPE=Release

    - name: Build
      run: cmake --build ${{github.workspace}}/build --config Release

    - name: Test
      run: ctest --test-dir ${{github.workspace}}/build --output-on-failure
```

## Deployment Artifacts

The build process produces:
- Static library: `libnetwork_client.a` (or `network_client.lib` on Windows)
- Demo executable: `netork_agent`
- Header files: `network_client.h`
- CMake configuration files for easy integration

Each platform build will produce artifacts in the corresponding `dist/<platform>` directory.