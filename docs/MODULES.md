# Module Documentation - CapturaCore

## 📋 Index

- [Common Module](#common-module)
- [Diagnostics Module](#diagnostics-module)
- [Core Module](#core-module)
- [Capture Module](#capture-module)
- [Pipeline Module](#pipeline-module)
- [Render Module](#render-module)
- [UI Module](#ui-module)

---

## 📦 Common Module

**Location**: `src/common/`  
**Purpose**: Shared types, result/error abstractions, and utilities.

Main responsibilities:

- Define common enums and string conversion helpers.
- Provide `Result<T>` and error types.
- Keep cross-module foundational code in one place.

---

## 🔍 Diagnostics Module

**Location**: `src/diagnostics/`  
**Purpose**: Structured logging.

Main responsibilities:

- Initialize file and console logging.
- Expose log macros used across the project.
- Keep operational diagnostics available during capture and rendering.

---

## 🎮 Core Module

**Location**: `src/core/`  
**Purpose**: Device and format abstractions.

Main responsibilities:

- Represent devices and capture formats.
- Select the best format for a device.
- Provide higher-level logic independent from DirectShow details.

---

## 📹 Capture Module

**Location**: `src/capture/`  
**Purpose**: DirectShow integration.

Main responsibilities:

- Enumerate capture devices.
- Build and control the DirectShow graph.
- Receive samples through a callback.

Important types:

- `ICaptureGraph`
- `DSCaptureGraph`
- `DSDeviceEnumerator`

---

## 🔄 Pipeline Module

**Location**: `src/pipeline/`  
**Purpose**: Safe transfer of frames between capture and rendering.

Main responsibilities:

- Define the `Frame` payload.
- Provide the bounded `FrameQueue`.
- Support low-latency producer/consumer behavior.

Design notes:

- Queue size is intentionally small.
- Older frames are dropped when the queue is full.

---

## 🎨 Render Module

**Location**: `src/render/`  
**Purpose**: GPU-accelerated presentation with Direct3D 11.

Main responsibilities:

- Create the D3D11 device and swap chain.
- Upload frame data into textures.
- Apply image processing in shaders.
- Present the preview image.

Important types:

- `IRenderer`
- `D3D11Renderer`
- `ImageProcessingParams`

---

## 🖼️ UI Module

**Location**: `src/ui/`  
**Purpose**: User interaction and application coordination.

Main responsibilities:

- Display the device list and preview area.
- Start and stop capture.
- Expose processing controls and diagnostics.
- Update runtime metrics.

Primary widgets:

- `MainWindow`
- `PreviewWidget`
- `DeviceListWidget`
- `SettingsDialog`
- `MetricsPanel`

---

## 🔗 Module Relationships

```mermaid
graph LR
    UI --> CORE
    UI --> RENDER
    CORE --> CAPTURE
    CAPTURE --> PIPELINE
    RENDER --> PIPELINE
    CORE --> COMMON
    CAPTURE --> COMMON
    RENDER --> COMMON
    UI --> DIAG[Diagnostics]
```

---

## 📚 Notes

- The modules are intentionally small and layered.
- Runtime UI strings are managed in UI code and were not renamed here.
- DirectShow-specific behavior stays in the capture module.

---

**Next**: [DATA_FLOW.md](DATA_FLOW.md) - Capture and render flow reference
