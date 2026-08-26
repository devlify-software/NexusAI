#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QNetworkAccessManager>
#include <memory>
class QNetworkReply;

namespace nexus::core::diagnostics {

struct UpdateInfo {
    bool available = false;
    QString currentVersion;
    QString latestVersion;
    QString releaseNotes;
    QString downloadUrl;
    QString htmlUrl;
};

class UpdateManager : public QObject {
    Q_OBJECT

public:
    explicit UpdateManager(const QString& currentVersion, QObject* parent = nullptr);
    ~UpdateManager() override = default;

    void checkForUpdates(const QString& feedUrl = "https://api.github.com/repos/nexusai/nexusai/releases/latest");

signals:
    void updateCheckCompleted(const UpdateInfo& info);
    void updateCheckFailed(const QString& errorMessage);

private slots:
    void onReplyFinished(QNetworkReply* reply);

private:
    QString currentVersion_;
    std::unique_ptr<QNetworkAccessManager> networkManager_;
};

} // namespace nexus::core::diagnostics
