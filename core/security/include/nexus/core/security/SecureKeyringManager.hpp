#pragma once

#include <QString>
#include <map>
#include <memory>
#include <string>

namespace nexus::core::security {

class SecureKeyringManager {
public:
    SecureKeyringManager() = default;
    ~SecureKeyringManager() = default;

    /// Stores a secret credential key securely in the OS credential manager or secure storage.
    static bool storeSecret(const QString& key, const QString& secret);

    /// Retrieves a secret credential key from the OS credential manager or secure storage.
    static QString retrieveSecret(const QString& key);

    /// Removes a stored secret credential.
    static bool deleteSecret(const QString& key);

    /// Helper for AES-style string obfuscation/encryption at rest for local SQLite / config data.
    static std::string encryptData(const std::string& input, const std::string& saltKey = "NexusAI_Secure_Salt_2026");
    static std::string decryptData(const std::string& input, const std::string& saltKey = "NexusAI_Secure_Salt_2026");
};

} // namespace nexus::core::security
