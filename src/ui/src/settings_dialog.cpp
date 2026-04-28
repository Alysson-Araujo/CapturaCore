#include "ui/settings_dialog.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QGridLayout>

namespace captura {

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(tr("Configurações de Processamento de Imagem"));
    setMinimumWidth(500);
    
    setupUI();
}

void SettingsDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    // Enable checkbox
    enableCheckBox_ = new QCheckBox(tr("Ativar processamento de imagem"), this);
    enableCheckBox_->setChecked(settings_.enabled);
    mainLayout->addWidget(enableCheckBox_);
    
    // Settings group
    auto* settingsGroup = new QGroupBox(tr("Ajustes de Qualidade"), this);
    auto* gridLayout = new QGridLayout(settingsGroup);
    
    // Sharpness (Nitidez)
    sharpnessLabel_ = new QLabel(tr("Nitidez:"), this);
    sharpnessSlider_ = new QSlider(Qt::Horizontal, this);
    sharpnessSlider_->setRange(0, 100);  // 0.0 a 1.0
    sharpnessSlider_->setValue(static_cast<int>(settings_.sharpness * 100));
    sharpnessValueLabel_ = new QLabel("0.00", this);
    sharpnessValueLabel_->setMinimumWidth(50);
    
    gridLayout->addWidget(sharpnessLabel_, 0, 0);
    gridLayout->addWidget(sharpnessSlider_, 0, 1);
    gridLayout->addWidget(sharpnessValueLabel_, 0, 2);
    
    // Contrast (Contraste)
    contrastLabel_ = new QLabel(tr("Contraste:"), this);
    contrastSlider_ = new QSlider(Qt::Horizontal, this);
    contrastSlider_->setRange(50, 200);  // 0.5 a 2.0
    contrastSlider_->setValue(static_cast<int>(settings_.contrast * 100));
    contrastValueLabel_ = new QLabel("1.00", this);
    contrastValueLabel_->setMinimumWidth(50);
    
    gridLayout->addWidget(contrastLabel_, 1, 0);
    gridLayout->addWidget(contrastSlider_, 1, 1);
    gridLayout->addWidget(contrastValueLabel_, 1, 2);
    
    // Brightness (Brilho)
    brightnessLabel_ = new QLabel(tr("Brilho:"), this);
    brightnessSlider_ = new QSlider(Qt::Horizontal, this);
    brightnessSlider_->setRange(50, 200);  // 0.5 a 2.0
    brightnessSlider_->setValue(static_cast<int>(settings_.brightness * 100));
    brightnessValueLabel_ = new QLabel("1.00", this);
    brightnessValueLabel_->setMinimumWidth(50);
    
    gridLayout->addWidget(brightnessLabel_, 2, 0);
    gridLayout->addWidget(brightnessSlider_, 2, 1);
    gridLayout->addWidget(brightnessValueLabel_, 2, 2);
    
    // Saturation
    saturationLabel_ = new QLabel(tr("Saturação:"), this);
    saturationSlider_ = new QSlider(Qt::Horizontal, this);
    saturationSlider_->setRange(0, 200);  // 0.0 a 2.0
    saturationSlider_->setValue(static_cast<int>(settings_.saturation * 100));
    saturationValueLabel_ = new QLabel("1.00", this);
    saturationValueLabel_->setMinimumWidth(50);
    
    gridLayout->addWidget(saturationLabel_, 3, 0);
    gridLayout->addWidget(saturationSlider_, 3, 1);
    gridLayout->addWidget(saturationValueLabel_, 3, 2);
    
    mainLayout->addWidget(settingsGroup);
    
    // Info label
    auto* infoLabel = new QLabel(
        tr("<i>Os ajustes são aplicados em tempo real usando a GPU.<br>"
           "Valores padrão: Nitidez=0.00, Contraste=1.00, Brilho=1.00, Saturação=1.00</i>"),
        this);
    infoLabel->setWordWrap(true);
    mainLayout->addWidget(infoLabel);
    
    mainLayout->addStretch();
    
    // Buttons
    auto* buttonLayout = new QHBoxLayout();
    
    resetButton_ = new QPushButton(tr("Restaurar Padrões"), this);
    applyButton_ = new QPushButton(tr("Aplicar"), this);
    closeButton_ = new QPushButton(tr("Fechar"), this);
    
    buttonLayout->addWidget(resetButton_);
    buttonLayout->addStretch();
    buttonLayout->addWidget(applyButton_);
    buttonLayout->addWidget(closeButton_);
    
    mainLayout->addLayout(buttonLayout);
    
    // Connections
    connect(enableCheckBox_, &QCheckBox::toggled, this, &SettingsDialog::onEnableToggled);
    connect(sharpnessSlider_, &QSlider::valueChanged, this, &SettingsDialog::onSharpnessChanged);
    connect(contrastSlider_, &QSlider::valueChanged, this, &SettingsDialog::onContrastChanged);
    connect(brightnessSlider_, &QSlider::valueChanged, this, &SettingsDialog::onBrightnessChanged);
    connect(saturationSlider_, &QSlider::valueChanged, this, &SettingsDialog::onSaturationChanged);
    connect(resetButton_, &QPushButton::clicked, this, &SettingsDialog::onResetDefaults);
    connect(applyButton_, &QPushButton::clicked, this, &SettingsDialog::onApply);
    connect(closeButton_, &QPushButton::clicked, this, &QDialog::accept);
    
    updateLabels();
}

void SettingsDialog::setSettings(const ImageProcessingSettings& settings) {
    settings_ = settings;
    
    enableCheckBox_->setChecked(settings_.enabled);
    sharpnessSlider_->setValue(static_cast<int>(settings_.sharpness * 100));
    contrastSlider_->setValue(static_cast<int>(settings_.contrast * 100));
    brightnessSlider_->setValue(static_cast<int>(settings_.brightness * 100));
    saturationSlider_->setValue(static_cast<int>(settings_.saturation * 100));
    
    updateLabels();
}

void SettingsDialog::onEnableToggled(bool enabled) {
    settings_.enabled = enabled;
    emitSettings();
}

void SettingsDialog::onSharpnessChanged(int value) {
    settings_.sharpness = value / 100.0f;
    updateLabels();
    emitSettings();
}

void SettingsDialog::onContrastChanged(int value) {
    settings_.contrast = value / 100.0f;
    updateLabels();
    emitSettings();
}

void SettingsDialog::onBrightnessChanged(int value) {
    settings_.brightness = value / 100.0f;
    updateLabels();
    emitSettings();
}

void SettingsDialog::onSaturationChanged(int value) {
    settings_.saturation = value / 100.0f;
    updateLabels();
    emitSettings();
}

void SettingsDialog::onResetDefaults() {
    settings_.sharpness = 0.0f;
    settings_.contrast = 1.0f;
    settings_.brightness = 1.0f;
    settings_.saturation = 1.0f;
    
    sharpnessSlider_->setValue(0);
    contrastSlider_->setValue(100);
    brightnessSlider_->setValue(100);
    saturationSlider_->setValue(100);
    
    updateLabels();
    emitSettings();
}

void SettingsDialog::onApply() {
    emitSettings();
}

void SettingsDialog::updateLabels() {
    sharpnessValueLabel_->setText(QString::number(settings_.sharpness, 'f', 2));
    contrastValueLabel_->setText(QString::number(settings_.contrast, 'f', 2));
    brightnessValueLabel_->setText(QString::number(settings_.brightness, 'f', 2));
    saturationValueLabel_->setText(QString::number(settings_.saturation, 'f', 2));
}

void SettingsDialog::emitSettings() {
    emit settingsChanged(settings_);
}

} // namespace captura
