#pragma once

#include <QMainWindow>
#include <QTimer>
#include <memory>
#include "capture/directshow/ds_capture_graph.hpp"
#include "pipeline/frame_queue.hpp"

namespace captura {

class DeviceListWidget;
class PreviewWidget;
class MetricsPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT
    
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
    
protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    
private slots:
    void onDeviceSelected(int index);
    void onRefreshDevices();
    void onStartCapture();
    void onStopCapture();
    void onSettings();
    void onDiagnostics();
    void onAbout();
    void onRenderFrame();
    void onToggleDeviceList(bool checked);
    void onToggleMetrics(bool checked);
    void onToggleAudioMonitor(bool checked);
    void onToggleLowLatency(bool checked);
    void onToggleFullscreen();
    
private:
    void setupUI();
    void setupMenus();
    void setupConnections();
    void setupStatusBar();
    void updateMetrics();
    void applyPreviewTuning();
    
    // UI components
    DeviceListWidget* deviceList_;
    PreviewWidget* previewWidget_;
    MetricsPanel* metricsPanel_;
    QDockWidget* deviceDock_;
    QDockWidget* metricsDock_;
    
    // Actions
    QAction* refreshAction_;
    QAction* startAction_;
    QAction* stopAction_;
    QAction* settingsAction_;
    QAction* diagnosticsAction_;
    QAction* exitAction_;
    QAction* toggleDeviceListAction_;
    QAction* toggleMetricsAction_;
    QAction* toggleAudioMonitorAction_;
    QAction* toggleLowLatencyAction_;
    
    // Capture system
    std::unique_ptr<capture::DSCaptureGraph> captureGraph_;
    std::unique_ptr<capture::FrameQueue> frameQueue_;
    QTimer* renderTimer_;
    
    // Metrics tracking
    uint64_t framesReceived_{0};
    uint64_t lastFrameNumber_{0};
    uint64_t audioBytesReceived_{0};
    uint64_t lastAudioBytes_{0};
    std::chrono::steady_clock::time_point lastFpsUpdate_;
    double currentFps_{0.0};
    
    // Fullscreen state
    bool isFullscreen_{false};
    bool audioMonitorEnabled_{true};
    bool lowLatencyMode_{true};
};

} // namespace captura
