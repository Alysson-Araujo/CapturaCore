#pragma once

#include "core/device_info.hpp"
#include <QListWidget>
#include <vector>
#include <optional>

namespace captura {

class DeviceListWidget : public QListWidget {
    Q_OBJECT
    
public:
    explicit DeviceListWidget(QWidget* parent = nullptr);
    
    void setDevices(const std::vector<DeviceInfo>& devices);
    void clearDevices();
    
    int getSelectedIndex() const;
    std::optional<DeviceInfo> getDeviceInfo(int index) const;
    
signals:
    void deviceSelected(int index);
    
private slots:
    void onItemSelectionChanged();
    
private:
    QString getDeviceIcon(DeviceType type) const;
    QString getStatusIndicator(DeviceStatus status) const;
    
    std::vector<DeviceInfo> devices_;
};

} // namespace captura
