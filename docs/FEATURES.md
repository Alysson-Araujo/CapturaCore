# Features and Business Rules - CapturaCore

## 📋 Index

- [Overview](#overview)
- [Core Features](#core-features)
- [Business Rules](#business-rules)
- [States and Transitions](#states-and-transitions)
- [Validations](#validations)
- [Use Cases](#use-cases)
- [Limitations and Restrictions](#limitations-and-restrictions)

---

## 🎯 Overview

This document summarizes the main behavior of CapturaCore and the rules that guide capture, rendering, and image processing.

---

## 🎮 Core Features

### 1. Device Enumeration

- Lists DirectShow video capture devices.
- Triggered at startup and by manual refresh.
- Includes available capture formats when they can be queried.

### 2. Device Selection

- A single device can be selected at a time.
- Capture actions depend on a valid selection.

### 3. Start Capture

- Chooses the best format automatically.
- Builds the DirectShow graph.
- Starts the renderer and the render timer.

### 4. Stop Capture

- Stops media flow.
- Clears queued frames.
- Keeps renderer resources available for reuse.

### 5. Frame Rendering

- Consumes frames in FIFO order.
- Renders through D3D11 with VSync.
- Updates metrics on a slower interval than the frame rate.

### 6. Image Processing

- Real-time sharpness, contrast, brightness, and saturation controls.
- Implemented in the pixel shader through a constant buffer.

### 7. Full-Screen Mode

- F11 toggles full screen.
- ESC exits full screen.

---

## 📐 Business Rules

### Capture

- Capture cannot start without a selected device.
- The application prefers the highest scoring format.
- If exact format application fails, the device default may still be used.
- Capture stop must continue cleanup even if one stop step fails.

### Rendering

- Rendering should not block waiting for frames.
- Render failures should not automatically stop capture.
- The renderer is reused between sessions when possible.

### Threading

- UI work stays on the main thread.
- The DirectShow callback should only copy data and enqueue frames.
- `FrameQueue` is the shared handoff structure between capture and rendering.

### Performance

- Queue size stays bounded.
- Drop-oldest behavior favors low latency over perfect frame retention.
- GPU parameter uploads should happen only when needed.

---

## 🔄 States and Transitions

### Capture State

```mermaid
stateDiagram-v2
    [*] --> STOPPED
    STOPPED --> STARTING : Start
    STARTING --> RUNNING : Graph ready
    RUNNING --> STOPPED : Stop
    RUNNING --> ERROR : Failure
    ERROR --> STOPPED : Cleanup

    note right of STOPPED
        No active capture
    end note

    note right of STARTING
        Building graph and renderer
    end note

    note right of RUNNING
        Frames are flowing and rendering
    end note

    note right of ERROR
        Cleanup returns to a safe state
    end note
```

### Renderer State

```mermaid
stateDiagram-v2
    [*] --> UNINITIALIZED
    UNINITIALIZED --> INITIALIZED : initialize
    INITIALIZED --> RESIZING : resize
    RESIZING --> INITIALIZED : recreate render target
```

---

## ✅ Validations

Examples of expected validation checks:

- Device ID is not empty.
- Frame dimensions are positive and within a supported range.
- FPS is within a sane operating interval.
- Processing parameters stay inside their allowed ranges.

Example:

```cpp
bool is_valid_processing_params(const ImageProcessingParams& p) {
    return p.enabled >= 0.0f && p.enabled <= 1.0f &&
           p.sharpness >= 0.0f && p.sharpness <= 1.0f &&
           p.contrast >= 0.5f && p.contrast <= 2.0f &&
           p.brightness >= 0.5f && p.brightness <= 2.0f &&
           p.saturation >= 0.0f && p.saturation <= 2.0f;
}
```

---

## 📝 Use Cases

### Webcam Preview

1. User opens the app.
2. The system enumerates devices.
3. User selects a webcam.
4. User starts capture.
5. The preview begins and metrics update.

### Real-Time Image Adjustment

1. User opens settings.
2. User enables processing.
3. User moves a slider.
4. The renderer receives new parameters.
5. The next rendered frame reflects the change.

### Full-Screen Presentation

1. User starts capture.
2. User presses F11.
3. UI chrome is hidden.
4. Preview remains active.
5. User presses ESC to return.

---

## ⚠️ Limitations and Restrictions

### Platform

- Windows only.
- Built around DirectShow and Direct3D 11.

### Performance Constraints

- Preview timing is driven by a 60 Hz UI timer.
- Very high frame rate sources may lead to dropped frames.
- 4K sources may work, but they are not the main optimization target.

### Hardware Constraints

- Requires a DirectX 11 capable GPU.
- Higher resolutions and frame rates benefit from USB 3.0 and a dedicated GPU.

---

## 📚 Related Documentation

- [README.md](../README.md) - Overview and quick start
- [ARCHITECTURE.md](ARCHITECTURE.md) - System architecture
- [MODULES.md](MODULES.md) - Module documentation
- [DATA_FLOW.md](DATA_FLOW.md) - Data flow and pipeline
