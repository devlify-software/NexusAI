#include "nexus/core/i18n/LocalizationManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <QCoreApplication>
#include <QTranslator>

#include <algorithm>

namespace nexus::core::i18n {

LocalizationManager::LocalizationManager(
    std::shared_ptr<core::config::ConfigurationManager> config, QObject* parent)
    : QObject(parent), config_(std::move(config)) {
    const auto stored = config_->get<std::string>("ui.locale", "en");
    setLocale(QString::fromStdString(stored));
}

LocalizationManager::~LocalizationManager() {
    if (activeTranslator_ != nullptr) {
        QCoreApplication::removeTranslator(activeTranslator_);
    }
}

std::vector<LocaleInfo> LocalizationManager::availableLocales() {
    return {
        {"en", "English"},
        {"es", "Español"},
    };
}

void LocalizationManager::installTranslatorFor(const QString& code) {
    if (code == "en") {
        return; // English is this codebase's source language — nothing to load.
    }

    auto* translator = new QTranslator(this);
    if (translator->load(":/translations/nexus_" + code + ".qm")) {
        QCoreApplication::installTranslator(translator);
        activeTranslator_ = translator;
    } else {
        // .qm missing or malformed — fail silently into "no translation
        // installed" (source-language English strings) rather than crash
        // or leave a half-installed translator around.
        delete translator;
    }
}

void LocalizationManager::setLocale(const QString& code) {
    const auto locales = availableLocales();
    const bool isKnown =
        std::any_of(locales.begin(), locales.end(), [&](const LocaleInfo& l) { return l.code == code; });
    const QString resolvedCode = isKnown ? code : QString("en");

    if (activeTranslator_ != nullptr) {
        QCoreApplication::removeTranslator(activeTranslator_);
        delete activeTranslator_;
        activeTranslator_ = nullptr;
    }

    installTranslatorFor(resolvedCode);

    currentLocale_ = resolvedCode;
    config_->set<std::string>("ui.locale", resolvedCode.toStdString());
    config_->save();
    emit localeChanged(resolvedCode);
}

} // namespace nexus::core::i18n
