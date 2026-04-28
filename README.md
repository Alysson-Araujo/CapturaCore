# CapturaCore - Professional Video Capture System

## Index

- [Overview](#overview)
- [Key Features](#key-features)
- [Project Structure](#project-structure)
- [Architecture](#architecture)
- [Build and Run](#build-and-run)
- [Detailed Documentation](#detailed-documentation)
- [Technologies Used](#technologies-used)

---

## Overview

**CapturaCore** is professional video capture software written in C++20 for Windows, designed to capture video from DirectShow devices (webcams, capture cards, game consoles) and render it in high quality using Direct3D 11.

### Key Differentiators

- **High Performance**: Automatically uses the dedicated GPU (offboard)
- **Superior Quality**: 16x anisotropic filter, automatic selection of the best format
- **Real-Time Processing**: Sharpness, contrast, brightness, and saturation adjustments
- **Modern Interface**: Qt 6 with resizable panels and full-screen mode
- **Modular Architecture**: Decoupled and testable components

---

## Main Features

### Video Capture
- **DirectShow Pipeline**: Native Windows capture
- **Automatic Format Selection**: Automatically chooses the best resolution/FPS
- **Multi-Device Support**: Webcams, HDMI capture cards, capture cards
- **Auto Detect**: Enumerates and detects connected devices

### Rendering
- **Direct3D 11**: GPU-accelerated rendering
- **Automatic GPU Selection**: Detects and uses the dedicated GPU (more VRAM)
- **16x Anisotropic Filter**: Maximum texture quality
- **VSync**: Vertical synchronization to eliminate tearing

### Image Processing
- **Real-Time**: Adjustments applied instantly through a constant buffer
- **Sharpness**: 0.0 to 1.0 - Unsharp mask filter
- **Contrast**: 0.5 to 2.0 - Contrast adjustment
- **Brightness**: 0.5 to 2.0 - Luminance adjustment
- **Saturation**: 0.0 to 2.0 - Color intensity adjustment
- **Toggle On/Off**: Disable processing for comparison

### Interface
- **Qt 6**: Modern and responsive graphical interface
- **Floating Panels**: Device list and resizable metrics
- **Full-Screen Mode**: F11 to toggle, ESC to exit
- **Real-Time Metrics**: FPS, resolution, video format
- **View Menu**: Show/hide panels individually

### Diagnostics
- **Structured Logging**: spdlog with log levels
- **Visual Metrics**: Real-time metrics dashboard
- **Persistent Logs**: Saved in `%APPDATA%/CapturaCore/logs/`

---

## Project Structure

```
software_captura_consoles_v2/
│
├── app/                          # Main application
│   ├── main.cpp                  # Entry point, COM/Qt initialization
│   └── CMakeLists.txt
│
├── src/                          # Source code (modules)
│   │
│   ├── common/                   # Common types and utilities
│   │   ├── include/common/
│   │   │   ├── error.hpp         # Error system
│   │   │   ├── result.hpp        # Result<T> pattern
│   │   │   └── types.hpp         # Enums and conversions
│   │   └── src/
│   │       └── error.cpp
│   │
│   ├── diagnostics/              # Logging system
│   │   ├── include/diagnostics/
│   │   │   └── logger.hpp        # Singleton logger (spdlog)
│   │   └── src/
│   │       └── logger.cpp
│   │
│   ├── core/                     # Core business logic
│   │   ├── include/core/
│   │   │   ├── device.hpp        # Abstract device
│   │   │   ├── device_manager.hpp # Device manager
│   │   │   └── capture_format.hpp # Capture format
│   │   └── src/
│   │       ├── device.cpp
│   │       ├── device_manager.cpp
│   │       └── capture_format.cpp
│   │
│   ├── capture/                  # DirectShow capture system
│   │   ├── include/capture/
│   │   │   ├── icapture_graph.hpp           # Abstract interface
│   │   │   └── directshow/
│   │   │       ├── qedit_compat.hpp         # DirectShow compatibility
│   │   │       ├── ds_device_enumerator.hpp # Device enumeration
│   │   │       └── ds_capture_graph.hpp     # DirectShow implementation
│   │   └── src/directshow/
│   │       ├── ds_device_enumerator.cpp
│   │       └── ds_capture_graph.cpp
│   │
│   ├── pipeline/                 # Frame pipeline
│   │   ├── include/pipeline/
│   │   │   ├── frame.hpp         # Frame structure
│   │   │   ├── frame_queue.hpp   # Thread-safe queue
│   │   │   └── sample_grabber.hpp # DirectShow callback
│   │   └── src/
│   │       ├── frame.cpp
│   │       ├── frame_queue.cpp
│   │       └── sample_grabber.cpp
│   │
│   ├── render/                   # D3D11 rendering system
│   │   ├── include/render/
│   │   │   ├── irenderer.hpp     # Abstract interface
│   │   │   └── d3d11_renderer.hpp # D3D11 implementation
│   │   └── src/
│   │       └── d3d11_renderer.cpp
│   │
│   └── ui/                       # Qt6 interface
│       ├── include/ui/
│       │   ├── main_window.hpp            # Main window
│       │   ├── device_list_widget.hpp     # Device list
│       │   ├── preview_widget.hpp         # D3D11 preview widget
│       │   ├── metrics_panel.hpp          # Metrics panel
│       │   └── settings_dialog.hpp        # Settings dialog
│       └── src/
│           ├── main_window.cpp
│           ├── device_list_widget.cpp
│           ├── preview_widget.cpp
│           ├── metrics_panel.cpp
│           └── settings_dialog.cpp
│
├── build/                        # Build directory (generated)
│   ├── bin/Release/              # Final executable
│   │   └── CapturaCore.exe
│   └── lib/Release/              # Static libraries
│
├── docs/                         # Detailed documentation
│   ├── ARCHITECTURE.md           # System architecture
│   ├── MODULES.md                # Module documentation
│   ├── DATA_FLOW.md              # Data flow
│   └── FEATURES.md               # Features and business rules
│
├── CMakeLists.txt                # Main build file
├── build.bat                     # Build script
├── README.md                     # This file
└── COMO_COMPILAR.md              # Build instructions

```

---

## Architecture

### High-Level Vision

```mermaid
graph TD
APP[APPLICATION app/<br/>main.cpp]

APP --> UI[UI Qt 6<br/>- MainWindow<br/>- Widgets<br/>- Dialogs]
APP --> CORE[CORE SYSTEM<br/>- DeviceManager<br/>- Device<br/>- CaptureFormat]

CORE --> UI
CORE --> CAPTURE[CAPTURE<br/>- DSCaptureGraph<br/>- Enumerator]

CAPTURE --> PIPELINE[PIPELINE<br/>- FrameQueue<br/>- SampleGrabber]

UI --> PIPELINE

PIPELINE --> RENDER[RENDER<br/>- D3D11Renderer<br/>- GPU Selection<br/>- Shaders]

style APP fill:#1f2937,stroke:#93c5fd,stroke-width:2px,color:#f9fafb
style UI fill:#0f172a,stroke:#60a5fa,stroke-width:2px,color:#f9fafb
style CORE fill:#052e16,stroke:#4ade80,stroke-width:2px,color:#ecfdf5
style CAPTURE fill:#3b0764,stroke:#c084fc,stroke-width:2px,color:#f5f3ff
style PIPELINE fill:#3f2a00,stroke:#f59e0b,stroke-width:2px,color:#fffbeb
style RENDER fill:#4c0519,stroke:#fb7185,stroke-width:2px,color:#fff1f2
```

### Layers

1. **Application Layer** (`app/`)
   - System initialization (COM, Qt, Logger)
   - Program entry point

2. **Interface Layer** (`src/ui/`)
   - Qt 6 graphical interface
   - Widgets, dialogs, events

3. **Business Layer** (`src/core/`)
   - Business logic
   - Device management
   - Hardware abstraction

4. **Capture Layer** (`src/capture/`)
   - Interface with DirectShow
   - Device enumeration
   - Pipeline configuration

5. **Pipeline Layer** (`src/pipeline/`)
   - Thread-safe frame queue
   - Capture callback
   - Buffer management

6. **Rendering Layer** (`src/render/`)
   - Direct3D 11 rendering
   - Image processing
   - Frame presentation

7. **Support Layers**
   - **Common** (`src/common/`): Types, errors, utilities
   - **Diagnostics** (`src/diagnostics/`): Logging and diagnostics

---

## Build and Run

### Prerequisites

- Windows 10/11 (64-bit)
- Visual Studio Build Tools 2022
- CMake 3.20+
- Qt 6.7.3 (MSVC 2019 64-bit)

### Quick Build

```batch
# Run the build script
build.bat
```

### Run

```batch
# Generated executable at:
build\bin\Release\CapturaCore.exe
```

For detailed instructions, see [COMO_COMPILAR.md](COMO_COMPILAR.md).

---

## Detailed Documentation

The complete documentation is organized into multiple files:

| Document | Description |
|-----------|-----------|
| [ARCHITECTURE.md](docs/ARCHITECTURE.md) | Detailed system architecture |
| [MODULES.md](docs/MODULES.md) | Documentation for each module |
| [DATA_FLOW.md](docs/DATA_FLOW.md) | Data flow and pipeline |
| [FEATURES.md](docs/FEATURES.md) | Features, business rules, and use cases |
| [COMO_COMPILAR.md](COMO_COMPILAR.md) | Build Guide |

---

## Technologies Used

### Core Technologies

| Technology | Version | Usage |
|------------|--------|-----|
| **C++** | C++20 | Main language |
| **CMake** | 3.20+ | Build system |
| **Qt** | 6.7.3 | Graphical interface |
| **DirectShow** | Windows SDK | Video capture |
| **Direct3D 11** | Windows SDK | GPU rendering |

### Libraries

| Library | Version | Usage |
|------------|--------|-----|
| **spdlog** | 1.12.0 | Structured logging |
| **nlohmann/json** | 3.11.3 | Configuration (future) |
| **Catch2** | Latest | Unit tests |

### Patterns and Techniques

- **Result Pattern**: Error handling without exceptions
- **RAII**: Automatic resource management
- **Smart Pointers**: Safe memory management
- **ComPtr**: COM object management
- **Pipeline Architecture**: Staged processing
- **Observer Pattern**: Qt signals/slots
- **Singleton Pattern**: Global logger

---

## Features

### Capture
- Automatic device enumeration
- Automatic selection of the best format (resolution x FPS)
- Support for multiple pixel formats
- Optimized DirectShow pipeline

### Rendering
- Direct3D 11 with dedicated GPU
- 16x anisotropic filter
- VSync to eliminate tearing
- Dynamic resizing

### Image Processing
- Sharpness (Unsharp mask)
- Contrast
- Brightness
- Saturation
- Real-time toggle on/off

### Interface
- Device list with icons
- Real-time preview
- Metrics (FPS, resolution, format)
- Full-screen mode (F11/ESC)
- Settings dialog
- Resizable floating panels

### Diagnostics
- Multi-level logging (Debug/Info/Warning/Error)
- Persistent logs in file
- Real-time visual metrics
- GPU and VRAM detection

---

## How to Use

### 1. Start Capture

1. Connect a capture device (webcam, capture card)
2. Run `CapturaCore.exe`
3. Select the device from the list on the left
4. Click "Start Capture" or press `Ctrl+P`

### 2. Adjust the Image

1. Menu **File** → **Settings** (or `Ctrl+,`)
2. Check "Enable Processing"
3. Adjust the sliders in real time:
   - **Sharpness**: To improve detail
   - **Contrast**: To adjust the difference between light and dark
   - **Brightness**: To adjust overall brightness
   - **Saturation**: To adjust color intensity

### 3. Full-Screen Mode

- Press **F11** to enter full screen
- Press **ESC** or **F11** again to exit

### 4. Hide/Show Panels

- Menu **View** → Check/uncheck:
  - **Device List**
  - **Metrics**

### 5. Diagnostic Logs

- Menu **Help** → **Diagnostics**
- Logs saved at: `%APPDATA%\CapturaCore\logs\captura_core.log`

---

## Troubleshooting

### Device does not appear in the list
- Check whether the device is connected
- Click "Refresh Devices" or press `Ctrl+R`
- Check Windows Device Manager

### Image upside down / inverted colors
- Automatically corrected (flipped texcoords + BGRA format)

### Low performance
- Dedicated GPU selected automatically
- Check for updated video drivers
- Reduce the device resolution/FPS

### Crash when starting capture
- Check logs in `%APPDATA%\CapturaCore\logs\`
- The device may be in use by another program
- Close other capture programs (OBS, etc.)

---

## Next Steps (Roadmap)

### Short Term
- [ ] Save settings to JSON file
- [ ] Snapshot button (capture image)
- [ ] Video recording to file

### Medium Term
- [ ] Audio support
- [ ] Information overlay in preview
- [ ] Color histogram

### Long Term
- [ ] Support for multiple simultaneous cameras
- [ ] RTMP streaming
- [ ] Plugins/extensions

---

## Development

### Code Structure

- **Namespaces**:
  - `captura::` - Common types, UI, core
  - `capture::` - Capture and rendering

- **Naming Conventions**:
  - Classes: `PascalCase`
  - Functions/methods: `snake_case`
  - Member variables: `snake_case_` (trailing underscore)
  - Constants: `UPPER_SNAKE_CASE`

### Add a New Module

1. Create a folder in `src/<module>/`
2. Structure it with `include/<module>/` and `src/`
3. Add `CMakeLists.txt`
4. Configure dependencies
5. Document it in `MODULES.md`

---

## License

This project is licensed under the [MIT License](LICENSE).

---

## Contributing

To contribute to the project:

1. Read [CONTRIBUTING.md](CONTRIBUTING.md)
2. Study the documentation in `docs/`
3. Keep the code style consistent
4. Add tests when possible
5. Document significant changes

---

## Support

For questions or problems:
- See the documentation in `docs/`
- Check logs in `%APPDATA%\CapturaCore\logs/`

---

**Developed with C++20, DirectShow, Direct3D 11, and Qt 6**
