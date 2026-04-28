#include "config/settings_manager.hpp"
#include "diagnostics/logger.hpp"
#include <fstream>

namespace captura {

SettingsManager& SettingsManager::instance() {
    static SettingsManager instance;
    return instance;
}

Result<void, Error> SettingsManager::load(const std::filesystem::path& path) {
    LOG_INFO("Loading settings from: {}", path.string());
    
    if (!std::filesystem::exists(path)) {
        LOG_WARN("Settings file not found, using defaults");
        settingsPath_ = path;
        return Result<void, Error>::ok();
    }
    
    try {
        std::ifstream file(path);
        if (!file.is_open()) {
            return Result<void, Error>::err(
                Error{ErrorCategory::Config, 0, "Failed to open settings file"});
        }
        
        file >> settings_;
        settingsPath_ = path;
        
        LOG_INFO("Settings loaded successfully");
        return Result<void, Error>::ok();
        
    } catch (const nlohmann::json::exception& ex) {
        return Result<void, Error>::err(
            Error{ErrorCategory::Config, 0, "Failed to parse settings", ex.what()});
    }
}

Result<void, Error> SettingsManager::save(const std::filesystem::path& path) {
    LOG_INFO("Saving settings to: {}", path.string());
    
    try {
        // Create directory if it doesn't exist
        if (!path.parent_path().empty()) {
            std::filesystem::create_directories(path.parent_path());
        }
        
        std::ofstream file(path);
        if (!file.is_open()) {
            return Result<void, Error>::err(
                Error{ErrorCategory::Config, 0, "Failed to create settings file"});
        }
        
        file << settings_.dump(4);  // Pretty print with 4 spaces
        settingsPath_ = path;
        
        LOG_INFO("Settings saved successfully");
        return Result<void, Error>::ok();
        
    } catch (const std::exception& ex) {
        return Result<void, Error>::err(
            Error{ErrorCategory::Config, 0, "Failed to save settings", ex.what()});
    }
}

Result<void, Error> SettingsManager::save() {
    if (settingsPath_.empty()) {
        return Result<void, Error>::err(
            Error{ErrorCategory::Config, 0, "No settings path specified"});
    }
    return save(settingsPath_);
}

bool SettingsManager::contains(const std::string& key) const {
    return settings_.contains(key);
}

void SettingsManager::clear() {
    LOG_INFO("Clearing all settings");
    settings_.clear();
}

} // namespace captura
