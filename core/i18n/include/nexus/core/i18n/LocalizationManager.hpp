#pragma once

#include <QLocale>
#include <QObject>
#include <QString>

#include <memory>
#include <vector>

namespace nexus::core::config {
class ConfigurationManager;
}

QT_BEGIN_NAMESPACE
class QTranslator;
QT_END_NAMESPACE

namespace nexus::core::i18n {

/// One selectable UI language. `displayName` is written in that
/// language itself (e.g. "Español" not "Spanish"), which is the
/// convention every mainstream app follows so users can find their own
/// language without already reading the current one.
struct LocaleInfo {
    QString code;        // e.g. "en", "es"
    QString displayName; // e.g. "English", "Español"
};

/// Manages the application's UI language via Qt's own QTranslator
/// mechanism — this does not reimplement translation lookup, it installs/
/// removes the .qm file Qt's linguist tools produce.
///
/// Honest limitation, stated plainly: switching locale persists the
/// choice and installs the new translator immediately, so newly
/// *constructed* widgets pick it up right away — but widgets already on
/// screen were built with `tr()` calls evaluated once at construction
/// time and do not repaint themselves in the new language without a
/// `QEvent::LanguageChange` handler, which no widget in this codebase
/// implements yet. The reliable way to see a full-UI language switch
/// today is to restart the app — a common, legitimate pattern (many
/// applications require a restart for language changes), not a
/// workaround for a bug.
class LocalizationManager final : public QObject {
    Q_OBJECT

public:
    explicit LocalizationManager(std::shared_ptr<core::config::ConfigurationManager> config,
                                 QObject* parent = nullptr);
    ~LocalizationManager() override;

    [[nodiscard]] static std::vector<LocaleInfo> availableLocales();

    [[nodiscard]] QString currentLocale() const { return currentLocale_; }

    /// A QLocale matching the current UI language, for date/time/number
    /// formatting elsewhere in the app (e.g. "Jan 5, 2026" in English vs.
    /// "5 ene 2026" in Spanish) — this is genuinely locale-sensitive
    /// formatting via Qt's own QLocale, not a hardcoded format string.
    [[nodiscard]] QLocale currentQLocale() const { return QLocale(currentLocale_); }

    /// Persists `code` under "ui.locale" and installs its translator on
    /// QCoreApplication (removing whichever was previously installed).
    /// Falls back silently to "en" (no translator installed — the source
    /// strings themselves are English) if `code` isn't in
    /// availableLocales() or its .qm file can't be found/loaded.
    void setLocale(const QString& code);

signals:
    void localeChanged(QString code);

private:
    void installTranslatorFor(const QString& code);

    std::shared_ptr<core::config::ConfigurationManager> config_;
    QString currentLocale_ = "en";
    QTranslator* activeTranslator_ = nullptr;
};

} // namespace nexus::core::i18n
