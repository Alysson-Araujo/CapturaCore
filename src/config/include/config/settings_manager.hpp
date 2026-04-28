#pragma once

#include "common/result.hpp"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <string>

namespace captura {

class SettingsManager {
public:
    static SettingsManager& instance();
    
    // Persistence
    Result<void, Error> load(const std::filesystem::path& path);
    Result<void, Error> save(const std::filesystem::path& path);
    Result<void, Error> save();  // Save to last loaded path
    
    // Getters
    template<typename T>
    T get(const std::string& key, T defaultValue) const {
        try {
            if (settings_.contains(key)) {
                return settings_[key].get<T>();
            }
        } catch (const nlohmann::json::exception&) {
            // Return default on parse error
        }
        return defaultValue;
    }
    
    // Setters
    template<typename T>
    void set(const std::string& key, const T& value) {
        settings_[key] = value;
    }
    
    // Check if key exists
    bool contains(const std::string& key) const;
    
    // Clear all settings
    void clear();
    
private:
    SettingsManager() = default;
    ~SettingsManager() = default;
    
    SettingsManager(const SettingsManager&) = delete;
    SettingsManager& operator=(const SettingsManager&) = delete;
    
    nlohmann::json settings_;
    std::filesystem::path settingsPath_;
};

} // namespace captura
