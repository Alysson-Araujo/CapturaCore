#pragma once

#include <QWidget>
#include <QLabel>

namespace captura {

class MetricsPanel : public QWidget {
    Q_OBJECT
    
public:
    explicit MetricsPanel(QWidget* parent = nullptr);
    
public slots:
    void updateResolution(const QString& resolution);
    void updateFPS(double fps);
    void updateFormat(const QString& format);
    void updateAudioRate(double kbps);
    void updateLatency(int latencyMs);
    
private:
    void setupUI();
    
    QLabel* resolutionLabel_;
    QLabel* fpsLabel_;
    QLabel* formatLabel_;
    QLabel* audioRateLabel_;
    QLabel* latencyLabel_;
    QLabel* dropsLabel_;
};

} // namespace captura
