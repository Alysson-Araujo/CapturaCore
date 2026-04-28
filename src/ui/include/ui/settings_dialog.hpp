#pragma once

#include <QDialog>
#include <QSlider>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>

namespace captura {

/**
 * @brief Image processing parameters
 */
struct ImageProcessingSettings {
    bool enabled = false;
    float sharpness = 0.0f;      // 0.0 a 1.0
    float contrast = 1.0f;        // 0.5 a 2.0
    float brightness = 1.0f;      // 0.5 a 2.0
    float saturation = 1.0f;      // 0.0 a 2.0
};

/**
 * @brief Image processing settings dialog
 */
class SettingsDialog : public QDialog {
    Q_OBJECT
    
public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    ~SettingsDialog() override = default;
    
    ImageProcessingSettings getSettings() const { return settings_; }
    void setSettings(const ImageProcessingSettings& settings);
    
signals:
    void settingsChanged(const ImageProcessingSettings& settings);
    
private slots:
    void onEnableToggled(bool enabled);
    void onSharpnessChanged(int value);
    void onContrastChanged(int value);
    void onBrightnessChanged(int value);
    void onSaturationChanged(int value);
    void onResetDefaults();
    void onApply();
    
private:
    void setupUI();
    void updateLabels();
    void emitSettings();
    
    ImageProcessingSettings settings_;
    
    // UI components
    QCheckBox* enableCheckBox_;
    
    QSlider* sharpnessSlider_;
    QLabel* sharpnessLabel_;
    QLabel* sharpnessValueLabel_;
    
    QSlider* contrastSlider_;
    QLabel* contrastLabel_;
    QLabel* contrastValueLabel_;
    
    QSlider* brightnessSlider_;
    QLabel* brightnessLabel_;
    QLabel* brightnessValueLabel_;
    
    QSlider* saturationSlider_;
    QLabel* saturationLabel_;
    QLabel* saturationValueLabel_;
    
    QPushButton* resetButton_;
    QPushButton* applyButton_;
    QPushButton* closeButton_;
};

} // namespace captura
