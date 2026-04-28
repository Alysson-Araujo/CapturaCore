#include "ui/metrics_panel.hpp"
#include <QVBoxLayout>
#include <QGroupBox>
#include <QFrame>

namespace captura {

MetricsPanel::MetricsPanel(QWidget* parent)
    : QWidget(parent) {
    setupUI();
}

void MetricsPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    // Stream info group
    auto* streamGroup = new QGroupBox(tr("Informações do Stream"), this);
    auto* streamLayout = new QVBoxLayout(streamGroup);
    
    resolutionLabel_ = new QLabel(tr("Resolução: --"), this);
    fpsLabel_ = new QLabel(tr("FPS: --"), this);
    formatLabel_ = new QLabel(tr("Formato: --"), this);
    audioRateLabel_ = new QLabel(tr("Audio: --"), this);
    
    streamLayout->addWidget(resolutionLabel_);
    streamLayout->addWidget(fpsLabel_);
    streamLayout->addWidget(formatLabel_);
    streamLayout->addWidget(audioRateLabel_);
    
    mainLayout->addWidget(streamGroup);
    
    // Performance group
    auto* perfGroup = new QGroupBox(tr("Performance"), this);
    auto* perfLayout = new QVBoxLayout(perfGroup);
    
    latencyLabel_ = new QLabel(tr("Latência: --"), this);
    dropsLabel_ = new QLabel(tr("Drops: 0"), this);
    
    perfLayout->addWidget(latencyLabel_);
    perfLayout->addWidget(dropsLabel_);
    
    mainLayout->addWidget(perfGroup);
    
    // Stretch to push content to top
    mainLayout->addStretch();
    
    setLayout(mainLayout);
}

void MetricsPanel::updateResolution(const QString& resolution) {
    resolutionLabel_->setText(tr("Resolução: %1").arg(resolution));
}

void MetricsPanel::updateFPS(double fps) {
    fpsLabel_->setText(tr("FPS: %1").arg(fps, 0, 'f', 2));
}

void MetricsPanel::updateFormat(const QString& format) {
    formatLabel_->setText(tr("Formato: %1").arg(format));
}

void MetricsPanel::updateAudioRate(double kbps) {
    audioRateLabel_->setText(tr("Audio: %1 kb/s").arg(kbps, 0, 'f', 2));
}

void MetricsPanel::updateLatency(int latencyMs) {
    QString color = "green";
    if (latencyMs > 100) color = "red";
    else if (latencyMs > 50) color = "orange";
    
    latencyLabel_->setText(
        tr("Latência: <span style='color:%1'>%2 ms</span>")
        .arg(color)
        .arg(latencyMs));
}

} // namespace captura
