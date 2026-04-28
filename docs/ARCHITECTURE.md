# CapturaCore Architecture

## Index

- [Architectural Overview](#architectural-overview)
- [System Layers](#system-layers)
- [Design Patterns](#design-patterns)
- [Startup Flow](#startup-flow)
- [Memory Management](#memory-management)
- [Error Handling](#error-handling)
- [Threading Model](#threading-model)
- [Module Dependencies](#module-dependencies)

---

## Architectural Overview

CapturaCore uses a layered architecture with clear separation between UI, capture, pipeline, and rendering responsibilities.

```mermaid
graph TB
subgraph APP[Application Layer]
    A1[main.cpp]
    A2[COM and Qt startup]
end

subgraph UI[UI Layer]
    U1[MainWindow]
    U2[PreviewWidget]
    U3[SettingsDialog]
    U4[MetricsPanel]
end

subgraph CORE[Core Layer]
    C1[DeviceManager]
    C2[DeviceInfo]
    C3[CaptureFormat]
end

subgraph CAPTURE[Capture Layer]
    CP1[ICaptureGraph]
    CP2[DSCaptureGraph]
    CP3[DSDeviceEnumerator]
end

subgraph PIPELINE[Pipeline Layer]
    P1[Frame]
    P2[FrameQueue]
    P3[SampleGrabber Callback]
end

subgraph RENDER[Render Layer]
    R1[IRenderer]
    R2[D3D11Renderer]
    R3[Shaders]
end

subgraph SUPPORT[Support Layer]
    S1[common]
    S2[diagnostics]
    S3[config]
end

APP --> UI
APP --> CORE
UI --> CORE
CORE --> CAPTURE
CAPTURE --> PIPELINE
UI --> PIPELINE
PIPELINE --> RENDER
UI --> RENDER
UI --> SUPPORT
CORE --> SUPPORT
CAPTURE --> SUPPORT
RENDER --> SUPPORT

style APP fill:#111827,stroke:#93c5fd,stroke-width:2px,color:#f9fafb
style UI fill:#0f172a,stroke:#60a5fa,stroke-width:2px,color:#f9fafb
style CORE fill:#052e16,stroke:#4ade80,stroke-width:2px,color:#ecfdf5
style CAPTURE fill:#3b0764,stroke:#c084fc,stroke-width:2px,color:#f5f3ff
style PIPELINE fill:#3f2a00,stroke:#f59e0b,stroke-width:2px,color:#fffbeb
style RENDER fill:#4c0519,stroke:#fb7185,stroke-width:2px,color:#fff1f2
style SUPPORT fill:#1f2937,stroke:#94a3b8,stroke-width:2px,color:#f8fafc
```

---

## System Layers

### 1. Application Layer

- Starts COM and Qt.
- Initializes logging.
- Creates and shows the main window.

### 2. UI Layer

- Receives user input.
- Coordinates device refresh, capture start/stop, settings, and diagnostics.
- Hosts the preview surface and metrics.

### 3. Core Layer

- Stores device and format abstractions.
- Chooses the best capture format.
- Hides DirectShow-specific details from the rest of the app.

### 4. Capture Layer

- Enumerates DirectShow devices.
- Builds the capture graph.
- Starts and stops media flow.

### 5. Pipeline Layer

- Moves frames from the DirectShow callback to the UI/render loop.
- Keeps latency bounded with a small queue.

### 6. Render Layer

- Uploads frames to the GPU.
- Applies image processing in the pixel shader.
- Presents the final image through the swap chain.

### 7. Support Layer

- Common types, error handling, logging, and configuration utilities.

---

## Design Patterns

### Result Pattern

- Used for explicit error propagation.
- Avoids exception-driven control flow in the hot path.

### RAII

- Used for COM objects, smart pointers, and locks.
- Keeps cleanup deterministic.

### Observer Pattern

- Implemented through Qt signals and slots.
- Keeps UI components decoupled.

### Interface-Based Design

- `ICaptureGraph` and `IRenderer` isolate platform-specific implementations.

---

## Startup Flow

```mermaid
flowchart TD
    A[main] --> B[Initialize COM]
    B --> C[Initialize logger]
    C --> D[Create QApplication]
    D --> E[Create MainWindow]
    E --> F[Build UI and connections]
    F --> G[Schedule automatic device refresh]
    G --> H[Show window]
    H --> I[Enter event loop]
```

Typical startup sequence:

1. `main()` initializes COM.
2. Logging is configured.
3. `QApplication` is created.
4. `MainWindow` builds the UI.
5. A delayed refresh enumerates devices.

---

## Memory Management

- `ComPtr` owns DirectShow and D3D11 COM resources.
- `unique_ptr` owns long-lived single-owner objects such as the capture graph and renderer.
- `shared_ptr` is used for frame objects shared across queue boundaries.

Ownership summary:

| Object | Owner | Lifetime |
|--------|-------|----------|
| `MainWindow` | Qt application | App lifetime |
| `DSCaptureGraph` | `MainWindow` | Active capture session |
| `FrameQueue` | `MainWindow` | Main window lifetime |
| `D3D11Renderer` | `PreviewWidget` | Preview widget lifetime |
| `Frame` | Queue and consumer | Until rendered and released |

---

## Error Handling

- Low-level modules return `Result<T>`.
- Errors carry both technical details and user-facing context.
- UI code logs technical details and shows user-safe messages.

Example flow:

1. DirectShow call fails.
2. Capture module returns `Result<void>::err(...)`.
3. UI logs the technical message.
4. UI displays a translated user-facing dialog.

---

## Threading Model

There are two relevant execution contexts:

1. Main Qt thread
2. DirectShow callback thread(s)

```mermaid
graph LR
    DS[DirectShow callback thread] --> FQ[FrameQueue]
    FQ --> QT[Qt main thread]
    QT --> GPU[D3D11 render/present]
```

Threading rules:

- UI work stays on the Qt main thread.
- The DirectShow callback must stay lightweight.
- `FrameQueue` is the synchronization boundary between capture and rendering.

---

## Module Dependencies

```mermaid
graph LR
    app --> ui
    ui --> core
    ui --> render
    ui --> diagnostics
    core --> capture
    core --> common
    capture --> pipeline
    capture --> common
    render --> pipeline
    render --> common
```

Rules:

- Upper layers depend on lower layers.
- Support modules can be used by multiple layers.
- The core layer stays independent from Qt UI details.

---

**Next**: [MODULES.md](MODULES.md) - Detailed module reference
