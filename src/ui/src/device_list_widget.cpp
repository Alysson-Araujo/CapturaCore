#include "ui/device_list_widget.hpp"
#include "diagnostics/logger.hpp"

namespace captura {

DeviceListWidget::DeviceListWidget(QWidget* parent)
    : QListWidget(parent) {
    
    setSelectionMode(QAbstractItemView::SingleSelection);
    setAlternatingRowColors(true);
    
    connect(this, &QListWidget::itemSelectionChanged,
            this, &DeviceListWidget::onItemSelectionChanged);
}

void DeviceListWidget::setDevices(const std::vector<DeviceInfo>& devices) {
    LOG_DEBUG("Setting {} devices in list widget", devices.size());
    
    devices_ = devices;
    clear();
    
    for (size_t i = 0; i < devices.size(); ++i) {
        const auto& device = devices[i];
        
        QString icon = getDeviceIcon(device.type);
        QString status = getStatusIndicator(device.status);
        QString name = QString::fromStdString(device.friendlyName);
        
        QString displayText = QString("%1 %2 %3").arg(icon, name, status);
        
        auto* item = new QListWidgetItem(displayText, this);
        
        // Color code based on status
        if (device.status == DeviceStatus::Available) {
            item->setForeground(QColor(200, 200, 200));
        } else if (device.status == DeviceStatus::InUse) {
            item->setForeground(QColor(255, 165, 0)); // Orange
        } else {
            item->setForeground(QColor(150, 150, 150)); // Gray
        }
        
        // Tooltip with details
        QString tooltip = QString(
            "Nome: %1\n"
            "Tipo: %2\n"
            "Status: %3\n"
            "Formatos: %4")
            .arg(name)
            .arg(QString::fromStdString(deviceTypeToString(device.type)))
            .arg(QString::fromStdString(deviceStatusToString(device.status)))
            .arg(device.supportedFormats.size());
        
        item->setToolTip(tooltip);
        
        addItem(item);
    }
    
    LOG_INFO("Device list updated with {} devices", devices.size());
}

void DeviceListWidget::clearDevices() {
    devices_.clear();
    clear();
}

int DeviceListWidget::getSelectedIndex() const {
    int row = currentRow();
    return row;
}

std::optional<DeviceInfo> DeviceListWidget::getDeviceInfo(int index) const {
    if (index < 0 || index >= static_cast<int>(devices_.size())) {
        return std::nullopt;
    }
    return devices_[index];
}

void DeviceListWidget::onItemSelectionChanged() {
    int index = currentRow();
    emit deviceSelected(index);
}

QString DeviceListWidget::getDeviceIcon(DeviceType type) const {
    switch (type) {
        case DeviceType::Webcam:
            return "🎥";
        case DeviceType::CaptureCard:
            return "📹";
        case DeviceType::VirtualCamera:
            return "💻";
        default:
            return "❓";
    }
}

QString DeviceListWidget::getStatusIndicator(DeviceStatus status) const {
    switch (status) {
        case DeviceStatus::Available:
            return "✓";
        case DeviceStatus::InUse:
            return "⚠";
        case DeviceStatus::Disconnected:
            return "✗";
        case DeviceStatus::Error:
            return "❌";
        default:
            return "";
    }
}

} // namespace captura
