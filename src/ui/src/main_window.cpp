#include "ui/main_window.hpp"
#include "ui/device_list_widget.hpp"
#include "ui/preview_widget.hpp"
#include "ui/metrics_panel.hpp"
#include "ui/settings_dialog.hpp"
#include "core/device_manager.hpp"
#include "diagnostics/logger.hpp"

#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QCloseEvent>
#include <QKeyEvent>
#include <memory>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <vector>

namespace captura {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , deviceList_(nullptr)
    , previewWidget_(nullptr)
    , metricsPanel_(nullptr)
    , frameQueue_(std::make_unique<capture::FrameQueue>(1))
    , renderTimer_(new QTimer(this))
    , lastFpsUpdate_(std::chrono::steady_clock::now())
{
    LOG_INFO("MainWindow initializing...");
    
    setWindowTitle("CapturaCore - Professional Video Capture");
    resize(1280, 720);
    
    setupUI();
    setupMenus();
    setupConnections();
    setupStatusBar();
    
    // Setup render timer for high-frequency preview updates
    connect(renderTimer_, &QTimer::timeout, this, &MainWindow::onRenderFrame);
    renderTimer_->setTimerType(Qt::PreciseTimer);
    
    // Auto-refresh devices on startup
    QTimer::singleShot(500, this, &MainWindow::onRefreshDevices);
    
    LOG_INFO("MainWindow initialized successfully");
}

MainWindow::~MainWindow() {
    if (captureGraph_ && captureGraph_->is_running()) {
        captureGraph_->stop();
    }
    LOG_INFO("MainWindow destroyed");
}

void MainWindow::setupUI() {
    // Central widget - Preview
    previewWidget_ = new PreviewWidget(this);
    setCentralWidget(previewWidget_);
    
    // Left dock - Device list
    auto* deviceDock = new QDockWidget(tr("Dispositivos"), this);
    deviceDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    deviceDock->setMinimumWidth(250);
    
    deviceList_ = new DeviceListWidget(deviceDock);
    deviceDock->setWidget(deviceList_);
    
    addDockWidget(Qt::LeftDockWidgetArea, deviceDock);
    deviceDock_ = deviceDock;
    
    // Right dock - Metrics
    auto* metricsDock = new QDockWidget(tr("Métricas"), this);
    metricsDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    metricsDock->setMinimumWidth(200);
    
    metricsPanel_ = new MetricsPanel(metricsDock);
    metricsDock->setWidget(metricsPanel_);
    
    addDockWidget(Qt::RightDockWidgetArea, metricsDock);
    metricsDock_ = metricsDock;
}

void MainWindow::setupMenus() {
    // File menu
    auto* fileMenu = menuBar()->addMenu(tr("&Arquivo"));
    
    settingsAction_ = new QAction(tr("&Configurações..."), this);
    settingsAction_->setShortcut(QKeySequence::Preferences);
    fileMenu->addAction(settingsAction_);
    
    fileMenu->addSeparator();
    
    exitAction_ = new QAction(tr("&Sair"), this);
    exitAction_->setShortcut(QKeySequence::Quit);
    fileMenu->addAction(exitAction_);
    
    // Device menu
    auto* deviceMenu = menuBar()->addMenu(tr("&Dispositivo"));
    
    refreshAction_ = new QAction(tr("&Atualizar Lista"), this);
    refreshAction_->setShortcut(QKeySequence::Refresh);
    deviceMenu->addAction(refreshAction_);
    
    deviceMenu->addSeparator();
    
    startAction_ = new QAction(tr("&Iniciar Captura"), this);
    startAction_->setShortcut(QKeySequence(tr("Ctrl+S")));
    startAction_->setEnabled(false);
    deviceMenu->addAction(startAction_);
    
    stopAction_ = new QAction(tr("&Parar Captura"), this);
    stopAction_->setShortcut(QKeySequence(tr("Ctrl+T")));
    stopAction_->setEnabled(false);
    deviceMenu->addAction(stopAction_);
    
    // View menu
    auto* viewMenu = menuBar()->addMenu(tr("&Exibir"));
    
    toggleDeviceListAction_ = new QAction(tr("&Lista de Dispositivos"), this);
    toggleDeviceListAction_->setCheckable(true);
    toggleDeviceListAction_->setChecked(true);
    viewMenu->addAction(toggleDeviceListAction_);
    
    toggleMetricsAction_ = new QAction(tr("&Métricas"), this);
    toggleMetricsAction_->setCheckable(true);
    toggleMetricsAction_->setChecked(true);
    viewMenu->addAction(toggleMetricsAction_);

    viewMenu->addSeparator();

    toggleAudioMonitorAction_ = new QAction(tr("&Monitor de Áudio"), this);
    toggleAudioMonitorAction_->setCheckable(true);
    toggleAudioMonitorAction_->setChecked(audioMonitorEnabled_);
    viewMenu->addAction(toggleAudioMonitorAction_);

    toggleLowLatencyAction_ = new QAction(tr("&Modo Baixa Latência"), this);
    toggleLowLatencyAction_->setCheckable(true);
    toggleLowLatencyAction_->setChecked(lowLatencyMode_);
    viewMenu->addAction(toggleLowLatencyAction_);
    
    // Tools menu
    auto* toolsMenu = menuBar()->addMenu(tr("&Ferramentas"));
    
    diagnosticsAction_ = new QAction(tr("&Diagnóstico..."), this);
    diagnosticsAction_->setShortcut(QKeySequence(tr("Ctrl+D")));
    toolsMenu->addAction(diagnosticsAction_);
    
    // Help menu
    auto* helpMenu = menuBar()->addMenu(tr("&Ajuda"));
    
    auto* aboutAction = new QAction(tr("&Sobre..."), this);
    helpMenu->addAction(aboutAction);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::setupConnections() {
    connect(refreshAction_, &QAction::triggered, this, &MainWindow::onRefreshDevices);
    connect(startAction_, &QAction::triggered, this, &MainWindow::onStartCapture);
    connect(stopAction_, &QAction::triggered, this, &MainWindow::onStopCapture);
    connect(settingsAction_, &QAction::triggered, this, &MainWindow::onSettings);
    connect(diagnosticsAction_, &QAction::triggered, this, &MainWindow::onDiagnostics);
    connect(exitAction_, &QAction::triggered, this, &QWidget::close);
    
    // View menu connections
    connect(toggleDeviceListAction_, &QAction::triggered, this, &MainWindow::onToggleDeviceList);
    connect(toggleMetricsAction_, &QAction::triggered, this, &MainWindow::onToggleMetrics);
    connect(toggleAudioMonitorAction_, &QAction::triggered, this, &MainWindow::onToggleAudioMonitor);
    connect(toggleLowLatencyAction_, &QAction::triggered, this, &MainWindow::onToggleLowLatency);
    
    // Device list connections
    connect(deviceList_, &DeviceListWidget::deviceSelected,
            this, &MainWindow::onDeviceSelected);
}

void MainWindow::setupStatusBar() {
    statusBar()->showMessage(tr("Pronto - Carregando dispositivos..."));
}

void MainWindow::closeEvent(QCloseEvent* event) {
    LOG_INFO("MainWindow close requested");
    
    // Stop capture if running
    if (captureGraph_ && captureGraph_->is_running()) {
        LOG_INFO("Stopping capture before closing");
        captureGraph_->stop();
        renderTimer_->stop();
    }
    
    event->accept();
}

void MainWindow::onDeviceSelected(int index) {
    LOG_INFO("Device selected at index: {}", index);
    
    if (index >= 0) {
        auto deviceInfo = deviceList_->getDeviceInfo(index);
        if (deviceInfo) {
            statusBar()->showMessage(
                tr("Selecionado: %1").arg(QString::fromStdString(deviceInfo->friendlyName)));
            
            // Enable start button
            startAction_->setEnabled(true);
            
            // Update metrics panel with device info
            auto& device = *deviceInfo;
            metricsPanel_->updateFormat(
                QString::fromStdString(device.friendlyName));
            
            if (!device.supportedFormats.empty()) {
                const auto& fmt = device.supportedFormats[0];
                metricsPanel_->updateResolution(
                    QString::fromStdString(
                        std::to_string(fmt.width) + "x" + std::to_string(fmt.height)));
                metricsPanel_->updateFPS(fmt.frameRate);
            }
        }
    } else {
        startAction_->setEnabled(false);
        statusBar()->showMessage(tr("Nenhum dispositivo selecionado"));
    }
}

void MainWindow::onRefreshDevices() {
    LOG_INFO("Refresh devices requested");
    statusBar()->showMessage(tr("Atualizando lista de dispositivos..."));
    
    deviceList_->clearDevices();
    
    // Create device manager and enumerate
    try {
        DeviceManager manager;
        auto result = manager.enumerateDevices();
        
        if (result.isOk()) {
            const auto& devices = result.value();
            
            if (devices.empty()) {
                statusBar()->showMessage(
                    tr("Nenhum dispositivo de captura encontrado"), 5000);
                QMessageBox::information(this, 
                    tr("Dispositivos"),
                    tr("Nenhum dispositivo de captura foi encontrado.\n\n"
                       "Verifique se:\n"
                       "• O dispositivo está conectado\n"
                       "• Os drivers estão instalados\n"
                       "• Outro programa não está usando o dispositivo"));
            } else {
                deviceList_->setDevices(devices);
                statusBar()->showMessage(
                    tr("Encontrados %1 dispositivo(s)").arg(devices.size()), 3000);
                LOG_INFO("Successfully enumerated {} devices", devices.size());
            }
        } else {
            const auto& error = result.error();
            QString errorMsg = QString::fromStdString(error.getUserFriendlyMessage());
            
            statusBar()->showMessage(tr("Erro ao enumerar dispositivos"), 5000);
            LOG_ERROR("Device enumeration failed: {}", error.toString());
            
            QMessageBox::critical(this,
                tr("Erro"),
                tr("Falha ao enumerar dispositivos:\n\n%1\n\n"
                   "Verifique os logs para mais detalhes.").arg(errorMsg));
        }
    } catch (const std::exception& ex) {
        LOG_ERROR("Exception during device enumeration: {}", ex.what());
        statusBar()->showMessage(tr("Erro ao enumerar dispositivos"), 5000);
        QMessageBox::critical(this,
            tr("Erro"),
            tr("Exceção ao enumerar dispositivos:\n\n%1").arg(ex.what()));
    }
}

void MainWindow::onStartCapture() {
    LOG_INFO("Start capture requested");
    
    int selectedIndex = deviceList_->getSelectedIndex();
    if (selectedIndex < 0) {
        QMessageBox::warning(this, tr("Aviso"),
            tr("Selecione um dispositivo primeiro."));
        return;
    }
    
    auto deviceInfo = deviceList_->getDeviceInfo(selectedIndex);
    if (!deviceInfo) {
        QMessageBox::warning(this, tr("Erro"),
            tr("Falha ao obter informações do dispositivo."));
        return;
    }
    
    LOG_INFO("Starting capture for device: {}", deviceInfo->friendlyName);
    
    // Check if device has supported formats
    if (deviceInfo->supportedFormats.empty()) {
        QMessageBox::warning(this, tr("Erro"),
            tr("O dispositivo não tem formatos de captura suportados."));
        return;
    }
    
    // Prioritize 60 FPS for responsive preview; then maximize resolution.
    // Previous logic favored pixel throughput (width*height*fps), which could
    // select 4K30 over 1080p60 and cap preview around 30 FPS.
    const CaptureFormat* bestFormat = nullptr;
    double bestFrameRate = -1.0;
    uint64_t bestPixels = 0;

    for (const auto& fmt : deviceInfo->supportedFormats) {
        const bool validFormat = fmt.width > 0 && fmt.height > 0 && fmt.frameRate > 0.0;
        if (!validFormat) {
            continue;
        }

        const bool isHighFps = fmt.frameRate >= 59.0;
        const uint64_t pixels = static_cast<uint64_t>(fmt.width) * static_cast<uint64_t>(fmt.height);

        if (!bestFormat) {
            bestFormat = &fmt;
            bestFrameRate = fmt.frameRate;
            bestPixels = pixels;
            continue;
        }

        const bool bestIsHighFps = bestFrameRate >= 59.0;

        if (isHighFps != bestIsHighFps) {
            if (isHighFps) {
                bestFormat = &fmt;
                bestFrameRate = fmt.frameRate;
                bestPixels = pixels;
            }
            continue;
        }

        const double fpsEpsilon = 0.01;
        if (fmt.frameRate > bestFrameRate + fpsEpsilon ||
            (std::abs(fmt.frameRate - bestFrameRate) <= fpsEpsilon && pixels > bestPixels)) {
            bestFormat = &fmt;
            bestFrameRate = fmt.frameRate;
            bestPixels = pixels;
        }
    }

    if (!bestFormat) {
        bestFormat = &deviceInfo->supportedFormats[0];
    }
    
    const auto& format = *bestFormat;
    
    LOG_INFO("Usando melhor formato: {}x{} @ {:.2f} FPS, {}", 
             format.width, format.height, format.frameRate,
             pixelFormatToString(format.pixelFormat));
    
    try {
        // Create capture graph
        captureGraph_ = std::make_unique<capture::DSCaptureGraph>();
        
        // Set frame callback to push to queue
        captureGraph_->set_frame_callback([this](capture::FramePtr frame) {
            frameQueue_->push(frame);
            framesReceived_++;
        });

        captureGraph_->set_audio_callback([this](const std::vector<uint8_t>& data,
                                                 uint32_t sampleRate,
                                                 uint16_t channels,
                                                 uint16_t bitsPerSample) {
            (void)sampleRate;
            (void)channels;
            (void)bitsPerSample;
            audioBytesReceived_ += data.size();
        });
        
        // Build the capture graph
        auto buildResult = captureGraph_->build(*deviceInfo, format);
        if (buildResult.isErr()) {
            LOG_ERROR("Failed to build capture graph: {}", buildResult.error().message);
            QMessageBox::critical(this, tr("Erro"),
                tr("Falha ao configurar captura:\n\n%1")
                .arg(QString::fromStdString(buildResult.error().getUserFriendlyMessage())));
            captureGraph_.reset();
            return;
        }
        
        // Start capture
        auto startResult = captureGraph_->start();
        if (startResult.isErr()) {
            LOG_ERROR("Failed to start capture: {}", startResult.error().message);
            QMessageBox::critical(this, tr("Erro"),
                tr("Falha ao iniciar captura:\n\n%1")
                .arg(QString::fromStdString(startResult.error().getUserFriendlyMessage())));
            captureGraph_.reset();
            return;
        }
        
        // Initialize renderer in preview widget
        if (!previewWidget_->initialize_renderer()) {
            QMessageBox::critical(this, tr("Erro"),
                tr("Falha ao inicializar o renderizador de vídeo."));
            captureGraph_->stop();
            captureGraph_.reset();
            return;
        }
        
        applyPreviewTuning();
        captureGraph_->set_audio_monitor_enabled(audioMonitorEnabled_);
        
        // Reset metrics
        framesReceived_ = 0;
        lastFrameNumber_ = 0;
        audioBytesReceived_ = 0;
        lastAudioBytes_ = 0;
        currentFps_ = 0.0;
        lastFpsUpdate_ = std::chrono::steady_clock::now();
        
        // Update UI
        startAction_->setEnabled(false);
        stopAction_->setEnabled(true);
        statusBar()->showMessage(tr("Capturando de: %1")
            .arg(QString::fromStdString(deviceInfo->friendlyName)));
        
        LOG_INFO("Capture started successfully");
        
    } catch (const std::exception& ex) {
        LOG_ERROR("Exception during capture start: {}", ex.what());
        QMessageBox::critical(this, tr("Erro"),
            tr("Exceção ao iniciar captura:\n\n%1").arg(ex.what()));
        captureGraph_.reset();
    }
}

void MainWindow::onStopCapture() {
    LOG_INFO("Stop capture requested");
    
    // Stop render timer
    renderTimer_->stop();
    
    // Stop capture
    if (captureGraph_) {
        if (captureGraph_->is_running()) {
            auto result = captureGraph_->stop();
            if (result.isErr()) {
                LOG_WARN("Error stopping capture: {}", result.error().message);
            }
        }
        captureGraph_.reset();
    }
    
    // Clear frame queue
    frameQueue_->clear();
    
    // Update UI
    startAction_->setEnabled(true);
    stopAction_->setEnabled(false);
    statusBar()->showMessage(tr("Captura parada"));
    
    LOG_INFO("Capture stopped");
}


void MainWindow::onRenderFrame() {
    // Get next frame from queue
    auto frame = frameQueue_->pop();
    if (!frame) {
        return;  // No frame available
    }
    
    // Render frame
    previewWidget_->render_frame(frame);
    
    // Update metrics
    updateMetrics();
}

void MainWindow::updateMetrics() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - lastFpsUpdate_).count();
    
    // Update FPS every 500ms
    if (elapsed >= 500) {
        uint64_t framesDiff = framesReceived_ - lastFrameNumber_;
        uint64_t audioDiff = audioBytesReceived_ - lastAudioBytes_;
        currentFps_ = (framesDiff * 1000.0) / elapsed;
        double audioKbps = (audioDiff * 8.0) / elapsed;
        
        metricsPanel_->updateFPS(currentFps_);
        metricsPanel_->updateAudioRate(audioKbps);
        
        lastFrameNumber_ = framesReceived_;
        lastAudioBytes_ = audioBytesReceived_;
        lastFpsUpdate_ = now;
    }
}

void MainWindow::onSettings() {
    LOG_INFO("Settings dialog requested");
    
    // Creates and configures the dialog
    auto* dialog = new SettingsDialog(this);
    
    // If the renderer is available, connect the signal
    if (previewWidget_ && previewWidget_->get_renderer()) {
        connect(dialog, &SettingsDialog::settingsChanged, this,
                [this](const ImageProcessingSettings& settings) {
                    if (auto* renderer = previewWidget_->get_renderer()) {
                        // Converts ImageProcessingSettings to ImageProcessingParams
                        capture::ImageProcessingParams params;
                        params.enabled = settings.enabled ? 1.0f : 0.0f;
                        params.sharpness = settings.sharpness;
                        params.contrast = settings.contrast;
                        params.brightness = settings.brightness;
                        params.saturation = settings.saturation;
                        
                        renderer->set_image_processing(params);
                        LOG_DEBUG("Configurações de processamento aplicadas em tempo real");
                    }
                });
    }
    
    // Shows the dialog
    dialog->exec();
    dialog->deleteLater();
}

void MainWindow::onDiagnostics() {
    LOG_INFO("Diagnostics dialog requested");
    
    // Show logs path
    QString logsPath = QString::fromStdString(
        (std::filesystem::path(getenv("APPDATA")) / "CapturaCore" / "logs").string());
    
    QMessageBox::information(this, tr("Diagnóstico"),
        tr("Logs estão salvos em:\n\n%1\n\n"
           "Abra captura_core.log para ver detalhes técnicos.").arg(logsPath));
}

void MainWindow::onAbout() {
    QMessageBox::about(this, tr("Sobre CapturaCore"),
        tr("<h3>CapturaCore 1.0.0</h3>"
           "<p>Sistema Profissional de Captura de Vídeo</p>"
           "<p><b>Stack Tecnológica:</b></p>"
           "<ul>"
           "<li>C++20</li>"
           "<li>DirectShow (Captura)</li>"
           "<li>Direct3D 11 (Renderização)</li>"
           "<li>Qt 6 (Interface)</li>"
           "</ul>"
           "<p>Desenvolvido em 2026</p>"));
}

void MainWindow::onToggleDeviceList(bool checked) {
    LOG_DEBUG("Toggle device list: {}", checked);
    
    if (deviceDock_) {
        deviceDock_->setVisible(checked);
    }
}

void MainWindow::onToggleMetrics(bool checked) {
    LOG_DEBUG("Toggle metrics: {}", checked);
    
    if (metricsDock_) {
        metricsDock_->setVisible(checked);
    }
}

void MainWindow::onToggleAudioMonitor(bool checked) {
    LOG_INFO("Audio monitor toggled: {}", checked);
    audioMonitorEnabled_ = checked;

    if (captureGraph_) {
        captureGraph_->set_audio_monitor_enabled(audioMonitorEnabled_);
    }

    statusBar()->showMessage(
        audioMonitorEnabled_ ? tr("Monitor de áudio ativado")
                             : tr("Monitor de áudio desativado"),
        2500);
}

void MainWindow::onToggleLowLatency(bool checked) {
    LOG_INFO("Low latency mode toggled: {}", checked);
    lowLatencyMode_ = checked;
    applyPreviewTuning();

    statusBar()->showMessage(
        lowLatencyMode_ ? tr("Modo baixa latência ativado")
                        : tr("Modo balanceado ativado"),
        2500);
}

void MainWindow::applyPreviewTuning() {
    const bool captureRunning = captureGraph_ && captureGraph_->is_running();

    if (auto* renderer = previewWidget_->get_renderer()) {
        renderer->set_vsync_enabled(!lowLatencyMode_);
    }

    if (captureRunning) {
        renderTimer_->start(lowLatencyMode_ ? 8 : 16);
    }
}

void MainWindow::onToggleFullscreen() {
    if (isFullscreen_) {
        // Sai de tela cheia
        showNormal();
        menuBar()->show();
        statusBar()->show();
        if (deviceDock_) deviceDock_->show();
        if (metricsDock_) metricsDock_->show();
        isFullscreen_ = false;
        LOG_INFO("Modo janela ativado");
    } else {
        // Entra em tela cheia
        showFullScreen();
        menuBar()->hide();
        statusBar()->hide();
        if (deviceDock_) deviceDock_->hide();
        if (metricsDock_) metricsDock_->hide();
        isFullscreen_ = true;
        LOG_INFO("Modo tela cheia ativado");
    }
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    // F11 - Alterna tela cheia
    if (event->key() == Qt::Key_F11) {
        onToggleFullscreen();
        event->accept();
        return;
    }
    
    // ESC - Sai de tela cheia se estiver em fullscreen
    if (event->key() == Qt::Key_Escape && isFullscreen_) {
        onToggleFullscreen();
        event->accept();
        return;
    }
    
    // Passa para a classe base para outros eventos
    QMainWindow::keyPressEvent(event);
}

} // namespace captura
