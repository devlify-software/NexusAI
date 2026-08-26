#include "nexus/core/diagnostics/AutoStartManager.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

namespace nexus::core::diagnostics {

namespace {

#if defined(Q_OS_LINUX)
QString autostartFilePath() {
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return configDir + "/autostart/nexusai.desktop";
}
#elif defined(Q_OS_MACOS)
QString launchAgentFilePath() {
    const QString homeDir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    return homeDir + "/Library/LaunchAgents/com.nexusai.desktop.plist";
}
#endif

} // namespace

bool AutoStartManager::isAutoStartEnabled() {
#if defined(Q_OS_WIN)
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                       QSettings::NativeFormat);
    return settings.contains("NexusAI");
#elif defined(Q_OS_MACOS)
    return QFile::exists(launchAgentFilePath());
#else
    return QFile::exists(autostartFilePath());
#endif
}

bool AutoStartManager::setAutoStartEnabled(bool enabled) {
    const QString appPath = QCoreApplication::applicationFilePath();

#if defined(Q_OS_WIN)
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                       QSettings::NativeFormat);
    if (enabled) {
        QString execVal = QString("\"%1\" --minimized").arg(QDir::toNativeSeparators(appPath));
        settings.setValue("NexusAI", execVal);
    } else {
        settings.remove("NexusAI");
    }
    return true;
#elif defined(Q_OS_MACOS)
    const QString plistPath = launchAgentFilePath();
    if (!enabled) {
        return QFile::remove(plistPath);
    }
    QDir().mkpath(QFileInfo(plistPath).absolutePath());
    QFile file(plistPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    QTextStream out(&file);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        << "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
           "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
        << "<plist version=\"1.0\">\n"
        << "<dict>\n"
        << "    <key>Label</key>\n"
        << "    <string>com.nexusai.desktop</string>\n"
        << "    <key>ProgramArguments</key>\n"
        << "    <array>\n"
        << "        <string>" << appPath << "</string>\n"
        << "        <string>--minimized</string>\n"
        << "    </array>\n"
        << "    <key>RunAtLoad</key>\n"
        << "    <true/>\n"
        << "</dict>\n"
        << "</plist>\n";
    return true;
#else
    const QString path = autostartFilePath();
    if (!enabled) {
        if (QFile::exists(path)) {
            return QFile::remove(path);
        }
        return true;
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    QTextStream out(&file);
    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name=NexusAI\n"
        << "Exec=" << appPath << " --minimized\n"
        << "Icon=nexusai\n"
        << "Comment=NexusAI Desktop Platform\n"
        << "Categories=Utility;Development;\n"
        << "Terminal=false\n"
        << "X-GNOME-Autostart-enabled=true\n";
    return true;
#endif
}

} // namespace nexus::core::diagnostics
