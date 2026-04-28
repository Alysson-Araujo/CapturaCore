#include "ui/main_window.hpp"
#include "diagnostics/logger.hpp"
#include "config/settings_manager.hpp"
#include "platform/com_initializer.hpp"

#include <QApplication>
#include <QStyleFactory>
#include <filesystem>
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        // Initialize Qt Application
        QApplication app(argc, argv);
        
        app.setApplicationName("CapturaCore");
        app.setApplicationVersion("1.0.0");
        app.setOrganizationName("CapturaCore");
        
        // Setup application directories
        std::filesystem::path appDataPath = 
            std::filesystem::path(getenv("APPDATA")) / "CapturaCore";
        std::filesystem::create_directories(appDataPath);
        
        std::filesystem::path logsPath = appDataPath / "logs";
        std::filesystem::create_directories(logsPath);
        
        // Initialize logger
        captura::Logger::instance().init(
            logsPath / "captura_core.log",
            spdlog::level::debug
        );
        
        LOG_INFO("=== CapturaCore Starting ===");
        LOG_INFO("Version: 1.0.0");
        LOG_INFO("Build: {}", __DATE__);
        LOG_INFO("App data path: {}", appDataPath.string());
        
        // Initialize COM for DirectShow
        captura::COMInitializer comInit;
        if (!comInit.isInitialized()) {
            LOG_ERROR("Failed to initialize COM");
            return 1;
        }
        
        // Load settings
        std::filesystem::path settingsPath = appDataPath / "settings.json";
        auto settingsResult = captura::SettingsManager::instance().load(settingsPath);
        if (settingsResult.isErr()) {
            LOG_WARN("Failed to load settings: {}", settingsResult.error().message);
            LOG_INFO("Using default settings");
        }
        
        // Apply theme
        QString theme = QString::fromStdString(
            captura::SettingsManager::instance().get<std::string>("theme", "dark"));
        
        if (theme == "dark") {
            app.setStyle(QStyleFactory::create("Fusion"));
            
            QPalette darkPalette;
            darkPalette.setColor(QPalette::Window, QColor(30, 30, 30));
            darkPalette.setColor(QPalette::WindowText, Qt::white);
            darkPalette.setColor(QPalette::Base, QColor(37, 37, 38));
            darkPalette.setColor(QPalette::AlternateBase, QColor(45, 45, 48));
            darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
            darkPalette.setColor(QPalette::ToolTipText, Qt::white);
            darkPalette.setColor(QPalette::Text, Qt::white);
            darkPalette.setColor(QPalette::Button, QColor(45, 45, 48));
            darkPalette.setColor(QPalette::ButtonText, Qt::white);
            darkPalette.setColor(QPalette::BrightText, Qt::red);
            darkPalette.setColor(QPalette::Link, QColor(0, 122, 204));
            darkPalette.setColor(QPalette::Highlight, QColor(0, 122, 204));
            darkPalette.setColor(QPalette::HighlightedText, Qt::black);
            
            app.setPalette(darkPalette);
            
            LOG_INFO("Applied dark theme");
        }
        
        // Create and show main window
        captura::MainWindow mainWindow;
        mainWindow.show();
        
        LOG_INFO("Main window shown, entering event loop");
        
        // Run application
        int result = app.exec();
        
        // Save settings on exit
        LOG_INFO("Application shutting down...");
        auto saveResult = captura::SettingsManager::instance().save();
        if (saveResult.isErr()) {
            LOG_ERROR("Failed to save settings: {}", saveResult.error().message);
        }
        
        captura::Logger::instance().flush();
        
        LOG_INFO("=== CapturaCore Exited ===");
        
        return result;
        
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        LOG_ERROR("Fatal exception: {}", ex.what());
        return 1;
    }
}
