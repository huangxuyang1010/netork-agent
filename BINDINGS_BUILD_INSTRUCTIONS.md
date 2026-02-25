# Cross-Platform Build Configuration for Network Library Bindings

## Android Build Configuration

### CMakeLists for Android NDK
```cmake
# CMakeLists.txt for Android
cmake_minimum_required(VERSION 3.4.1)

# Build the core C++ library
add_library(network_core STATIC
    network_client.cpp
    unified_network_interface.cpp
    jni_wrapper.cpp
)

# Set properties for the library
set_target_properties(network_core PROPERTIES
    CXX_STANDARD 17
    CXX_EXTENSIONS OFF
)

# Find required libraries
find_library(log-lib log)

# Link libraries
target_link_libraries(network_core
    ${log-lib}
    # Add dependencies like cpr, curl, etc.
)
```

### Gradle Configuration for AAR
```gradle
// build.gradle for Android library module
apply plugin: 'com.android.library'

android {
    compileSdkVersion 33

    defaultConfig {
        minSdkVersion 21
        targetSdkVersion 33

        testInstrumentationRunner "androidx.test.runner.AndroidJUnitRunner"
        consumerProguardFiles "consumer-rules.pro"

        externalNativeBuild {
            cmake {
                cppFlags "-std=c++17 -frtti -fexceptions"
                arguments "-DANDROID_STL=c++_shared"
            }
        }

        ndk {
            abiFilters 'arm64-v8a', 'armeabi-v7a', 'x86', 'x86_64'
        }
    }

    externalNativeBuild {
        cmake {
            path "CMakeLists.txt"
            version "3.18.1"
        }
    }

    buildTypes {
        release {
            minifyEnabled false
            proguardFiles getDefaultProguardFile('proguard-android-optimize.txt'), 'proguard-rules.pro'
        }
    }
}

dependencies {
    implementation fileTree(dir: "libs", include: ["*.jar"])
    implementation 'androidx.appcompat:appcompat:1.4.0'
    testImplementation 'junit:junit:4.13.2'
    androidTestImplementation 'androidx.test.ext:junit:1.1.3'
    androidTestImplementation 'androidx.test.espresso:espresso-core:3.4.0'
}
```

### AndroidManifest.xml for the Library
```xml
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="com.network.core">

    <!-- Permissions needed for network access -->
    <uses-permission android:name="android.permission.INTERNET" />
    <uses-permission android:name="android.permission.ACCESS_NETWORK_STATE" />

</manifest>
```

## iOS Build Configuration

### Xcode Project Configuration
The iOS framework will be built with these specifications:
- Supported architectures: arm64, armv7, x86_64 (simulator)
- Deployment target: iOS 11.0 or later
- Uses Objective-C++ wrapper for C++ core
- Static library linking for minimal app size impact

### Podspec Configuration
```ruby
# NetworkClient.podspec
Pod::Spec.new do |spec|
  spec.name         = 'NetworkClient'
  spec.version      = '1.0.0'
  spec.summary      = 'Cross-platform network client library'
  spec.description  = <<-DESC
                        A high-performance, cross-platform network client library
                        with support for multiple protocols and advanced features.
                       DESC
  spec.homepage     = 'https://github.com/your-org/network-client'
  spec.license      = { :type => 'MIT', :file => 'LICENSE' }
  spec.author       = { 'Your Name' => 'your.email@example.com' }
  spec.platform     = :ios, '11.0'
  spec.source       = { :git => 'https://github.com/your-org/network-client.git', :tag => "#{spec.version}" }
  spec.source_files = 'include/**/*.{h,hpp}', 'src/**/*.{h,cpp,m,mm}'
  spec.public_header_files = 'include/**/*.h'
  spec.requires_arc = true
  spec.compiler_flags = '-std=c++17'
  spec.pod_target_xcconfig = {
    'CLANG_CXX_LANGUAGE_STANDARD' => 'c++17',
    'CLANG_CXX_LIBRARY' => 'libc++'
  }
end
```

## Build Scripts

### Android Build Script
```bash
#!/bin/bash
# build_android.sh

set -e

echo "Building Android AAR..."

# Setup environment variables
export ANDROID_NDK_HOME=${ANDROID_NDK_HOME:-$ANDROID_HOME/ndk/21.4.7075529}

# Build for each ABI
for abi in "arm64-v8a" "armeabi-v7a" "x86" "x86_64"; do
    echo "Building for $abi..."
    cmake \
        -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
        -DANDROID_ABI=$abi \
        -DANDROID_NATIVE_API_LEVEL=21 \
        -DANDROID_STL=c++_shared \
        -DCMAKE_BUILD_TYPE=Release \
        -H. -Bbuild_android_$abi
    cmake --build build_android_$abi --parallel
done

echo "Android build completed!"
```

### iOS Build Script
```bash
#!/bin/bash
# build_ios.sh

set -e

echo "Building iOS Framework..."

IOS_SDK="iphoneos"
IOS_SIMULATOR_SDK="iphonesimulator"

# Build for device
echo "Building for iOS device..."
xcodebuild -configuration Release \
           -sdk $IOS_SDK \
           -project NetworkClient.xcodeproj \
           -target NetworkClient \
           BUILD_DIR=./build/ios-device

# Build for simulator
echo "Building for iOS simulator..."
xcodebuild -configuration Release \
           -sdk $IOS_SIMULATOR_SDK \
           -project NetworkClient.xcodeproj \
           -target NetworkClient \
           BUILD_DIR=./build/ios-simulator

# Create universal framework
echo "Creating universal framework..."
mkdir -p build/ios-universal/NetworkClient.framework

# Copy headers
cp -r build/ios-device/Release-iphoneos/NetworkClient.framework/Headers build/ios-universal/NetworkClient.framework/
cp -r build/ios-device/Release-iphoneos/NetworkClient.framework/Modules build/ios-universal/NetworkClient.framework/

# Create universal binary
lipo -create \
    build/ios-device/Release-iphoneos/NetworkClient.framework/NetworkClient \
    build/ios-simulator/Release-iphonesimulator/NetworkClient.framework/NetworkClient \
    -output build/ios-universal/NetworkClient.framework/NetworkClient

echo "iOS build completed!"
```

## Distribution Package Structure

The final distributed packages will include:

### Android AAR Contents:
```
network-client-{version}.aar
├── AndroidManifest.xml
├── classes.jar (Java interfaces)
├── jni/
│   ├── arm64-v8a/libnetwork.so
│   ├── armeabi-v7a/libnetwork.so
│   ├── x86/libnetwork.so
│   └── x86_64/libnetwork.so
├── res/
└── proguard.txt
```

### iOS Framework Contents:
```
NetworkClient.framework
├── NetworkClient (universal binary)
├── Headers/
│   ├── NetworkClient.h
│   ├── HttpResponse.h
│   └── ... other headers
├── Modules/
│   └── module.modulemap
└── Info.plist
```

## API Consistency

Both Android and iOS bindings will expose identical APIs with the same method signatures, allowing developers to use the same patterns across platforms.

### Java/Kotlin Example:
```kotlin
val client = NetworkClient()
val response = client.performGet("https://api.example.com/data", mapOf("User-Agent" to "MyApp"))
```

### Swift Example:
```swift
let client = NetworkClient()
let response = client.performGet("https://api.example.com/data", headers: ["User-Agent": "MyApp"])
```