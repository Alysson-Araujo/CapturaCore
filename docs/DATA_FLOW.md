# Data Flow and Pipeline - CapturaCore

## 📋 Index

- [Overview](#overview)
- [Complete Capture Flow](#complete-capture-flow)
- [Startup Flow](#startup-flow)
- [Rendering Flow](#rendering-flow)
- [Settings Flow](#settings-flow)
- [Thread Model](#thread-model)
- [Sequence Diagrams](#sequence-diagrams)
- [Performance and Optimizations](#performance-and-optimizations)

---

## 🌊 Overview

CapturaCore uses a bounded real-time pipeline from DirectShow capture to GPU presentation.

```mermaid
graph LR
    CAM[Camera or Capture Card] --> DS[DirectShow Capture Thread]
    DS --> Q[FrameQueue]
    Q --> UI[Qt Main Thread]
    UI --> D3D[D3D11 Renderer]
    D3D --> MON[Monitor]
```

---

## 📹 Complete Capture Flow

```mermaid
flowchart TD
    A[Physical device] --> B[Driver]
    B --> C[DirectShow source filter]
    C --> D[Sample Grabber]
    D --> E[Callback builds Frame]
    E --> F[Push into FrameQueue]
    F --> G[Qt timer tick]
    G --> H[Pop next frame]
    H --> I[Upload texture]
    I --> J[Run shaders]
    J --> K[Present swap chain]
```

Step summary:

1. DirectShow receives video samples.
2. The callback copies sample bytes into a `Frame`.
3. The frame is pushed into `FrameQueue`.
4. The UI timer pops the next frame.
5. The renderer uploads the frame to the GPU.
6. The pixel shader applies optional image processing.
7. The swap chain presents the result.

---

## 🚀 Startup Flow

```mermaid
flowchart TD
    A[main] --> B[COM init]
    B --> C[Logger init]
    C --> D[QApplication]
    D --> E[MainWindow]
    E --> F[Create FrameQueue]
    F --> G[Delayed refresh devices]
    G --> H[Device list updated]
```

---

## 🎬 Rendering Flow

The render loop runs on a Qt timer.

1. Timer fires at roughly 60 Hz.
2. `MainWindow::onRenderFrame()` pops the next frame.
3. If no frame is available, the tick exits immediately.
4. `PreviewWidget` forwards the frame to `D3D11Renderer`.
5. The renderer updates the texture and draws a fullscreen quad.
6. `Present()` displays the output with VSync.

Pipeline details:

```text
Input Assembler -> Vertex Shader -> Rasterizer -> Pixel Shader -> Output Merger
```

---

## ⚙️ Settings Flow

```mermaid
flowchart TD
    A[User opens Settings] --> B[SettingsDialog]
    B --> C[User changes slider]
    C --> D[Dialog emits settingsChanged]
    D --> E[MainWindow converts to ImageProcessingParams]
    E --> F[Renderer stores new parameters]
    F --> G[Next render updates constant buffer]
    G --> H[Shader uses new values]
```

Notes:

- Settings changes do not rebuild the capture graph.
- The renderer applies the new parameters on the next rendered frame.
- Visible latency is typically about one frame.

---

## 🧵 Thread Model

```mermaid
graph TB
    subgraph MAIN[Qt Main Thread]
        A[UI events]
        B[Timer]
        C[D3D11 rendering]
    end

    subgraph CAP[DirectShow Thread]
        D[Buffer callback]
        E[Frame allocation and copy]
    end

    CAP <--> FQ[FrameQueue]
    MAIN <--> FQ
```

Synchronization rules:

- `push()` is called from DirectShow callback threads.
- `pop()` is called from the main thread.
- Queue access is protected by a mutex.
- The callback does minimal work to avoid blocking capture.

---

## 🔍 Sequence Diagrams

### Start Capture

```mermaid
sequenceDiagram
    participant U as User
    participant MW as MainWindow
    participant CG as DSCaptureGraph
    participant DS as DirectShow
    participant Q as FrameQueue
    participant R as D3D11Renderer

    U->>MW: Start capture
    MW->>CG: build(device, format)
    CG->>DS: Create graph and connect filters
    DS-->>CG: Graph ready
    MW->>CG: start()
    CG->>DS: Run()
    MW->>R: initialize()
    DS->>Q: push(frame)
    MW->>Q: pop()
    MW->>R: render(frame)
```

---

## 📊 Performance and Optimizations

Current design choices:

- Small queue to keep latency bounded.
- Drop-oldest policy when the queue is full.
- Dedicated GPU preference when selecting the adapter.
- Dynamic texture mapping for uploads.
- Anisotropic sampler for preview quality.

Typical bottlenecks:

| Bottleneck | Symptom | Mitigation |
|-----------|---------|------------|
| USB bandwidth | Capture drops | Lower resolution/FPS |
| CPU copy cost | High CPU usage | Keep callback minimal |
| GPU upload cost | Render latency | Reuse textures when possible |
| VSync wait | One-frame latency | Accept for tear-free preview |

---

**Next**: [FEATURES.md](FEATURES.md) - Features and business rules
