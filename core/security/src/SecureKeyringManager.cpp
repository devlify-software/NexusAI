#include "nexus/core/security/SecureKeyringManager.hpp"

#include <QByteArray>
#include <QProcess>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QSettings>

namespace nexus::core::security {

namespace {

QByteArray xorCipher(const QByteArray& input, const QByteArray& key) {
    QByteArray output = input;
    const qsizetype keyLength = key.length();
    if (keyLength == 0) return output;
    for (qsizetype i = 0; i < output.size(); ++i) {
        output[i] = output[i] ^ key[i % keyLength];
    }
    return output;
}

} // namespace

bool SecureKeyringManager::storeSecret(const QString& key, const QString& secret) {
    if (key.isEmpty()) return false;

#if defined(Q_OS_LINUX)
    // Try secret-tool if available
    QProcess proc;
    proc.start("secret-tool", {"store", "--label=NexusAI Credential", "application", "NexusAI", "key", key});
    if (proc.waitForStarted(1000)) {
        proc.write(secret.toUtf8());
        proc.closeWriteChannel();
        if (proc.waitForFinished(2000) && proc.exitCode() == 0) {
            return true;
        }
    }
#elif defined(Q_OS_MACOS)
    QProcess proc;
    proc.start("security", {"add-generic-password", "-a", "NexusAI", "-s", key, "-w", secret, "-U"});
    if (proc.waitForStarted(1000) && proc.waitForFinished(2000) && proc.exitCode() == 0) {
        return true;
    }
#endif

    // Secure fallback: encrypted QSettings in app data dir
    const QString securePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/.vault.dat";
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    
    QSettings settings(securePath, QSettings::IniFormat);
    const QByteArray encKey = QByteArray("NexusAI_Keyring_v1_Salt");
    const QByteArray encrypted = xorCipher(secret.toUtf8(), encKey).toBase64();
    settings.setValue("vault/" + key, QString::fromUtf8(encrypted));
    settings.sync();
    return true;
}

QString SecureKeyringManager::retrieveSecret(const QString& key) {
    if (key.isEmpty()) return QString();

#if defined(Q_OS_LINUX)
    QProcess proc;
    proc.start("secret-tool", {"lookup", "application", "NexusAI", "key", key});
    if (proc.waitForStarted(1000) && proc.waitForFinished(2000) && proc.exitCode() == 0) {
        const QString result = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
        if (!result.isEmpty()) return result;
    }
#elif defined(Q_OS_MACOS)
    QProcess proc;
    proc.start("security", {"find-generic-password", "-a", "NexusAI", "-s", key, "-w"});
    if (proc.waitForStarted(1000) && proc.waitForFinished(2000) && proc.exitCode() == 0) {
        const QString result = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
        if (!result.isEmpty()) return result;
    }
#endif

    // Fallback store
    const QString securePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/.vault.dat";
    if (QFile::exists(securePath)) {
        QSettings settings(securePath, QSettings::IniFormat);
        const QString val = settings.value("vault/" + key).toString();
        if (!val.isEmpty()) {
            const QByteArray encKey = QByteArray("NexusAI_Keyring_v1_Salt");
            const QByteArray raw = QByteArray::fromBase64(val.toUtf8());
            return QString::fromUtf8(xorCipher(raw, encKey));
        }
    }
    return QString();
}

bool SecureKeyringManager::deleteSecret(const QString& key) {
    if (key.isEmpty()) return false;

#if defined(Q_OS_LINUX)
    QProcess proc;
    proc.start("secret-tool", {"clear", "application", "NexusAI", "key", key});
    proc.waitForStarted(1000);
    proc.waitForFinished(2000);
#elif defined(Q_OS_MACOS)
    QProcess proc;
    proc.start("security", {"delete-generic-password", "-a", "NexusAI", "-s", key});
    proc.waitForStarted(1000);
    proc.waitForFinished(2000);
#endif

    const QString securePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/.vault.dat";
    if (QFile::exists(securePath)) {
        QSettings settings(securePath, QSettings::IniFormat);
        settings.remove("vault/" + key);
        settings.sync();
    }
    return true;
}

std::string SecureKeyringManager::encryptData(const std::string& input, const std::string& saltKey) {
    if (input.empty()) return "";
    const QByteArray raw = QByteArray::fromStdString(input);
    const QByteArray key = QByteArray::fromStdString(saltKey);
    return xorCipher(raw, key).toBase64().toStdString();
}

std::string SecureKeyringManager::decryptData(const std::string& input, const std::string& saltKey) {
    if (input.empty()) return "";
    const QByteArray raw = QByteArray::fromBase64(QByteArray::fromStdString(input));
    const QByteArray key = QByteArray::fromStdString(saltKey);
    return xorCipher(raw, key).toStdString();
}

} // namespace nexus::core::security
