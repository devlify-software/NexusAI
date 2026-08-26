#include "nexus/core/diagnostics/UpdateManager.hpp"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>

namespace nexus::core::diagnostics {

UpdateManager::UpdateManager(const QString& currentVersion, QObject* parent)
    : QObject(parent), currentVersion_(currentVersion), networkManager_(std::make_unique<QNetworkAccessManager>(this)) {}

void UpdateManager::checkForUpdates(const QString& feedUrl) {
    QUrl url(feedUrl);
    if (!url.isValid()) {
        emit updateCheckFailed(tr("Invalid update feed URL: %1").arg(feedUrl));
        return;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "NexusAI-Desktop/" + currentVersion_);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply* reply = networkManager_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onReplyFinished(reply);
        reply->deleteLater();
    });
}

void UpdateManager::onReplyFinished(QNetworkReply* reply) {
    if (reply->error() != QNetworkReply::NoError) {
        emit updateCheckFailed(tr("Network error checking for updates: %1").arg(reply->errorString()));
        return;
    }

    QByteArray data = reply->readAll();
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        emit updateCheckFailed(tr("Failed to parse update release metadata JSON."));
        return;
    }

    QJsonObject obj = doc.object();
    QString latestTag = obj.value("tag_name").toString();
    if (latestTag.startsWith("v", Qt::CaseInsensitive)) {
        latestTag.remove(0, 1);
    }

    UpdateInfo info;
    info.currentVersion = currentVersion_;
    info.latestVersion = latestTag;
    info.releaseNotes = obj.value("body").toString();
    info.htmlUrl = obj.value("html_url").toString();

    // Parse assets array if available
    QJsonArray assets = obj.value("assets").toArray();
    if (!assets.isEmpty()) {
        info.downloadUrl = assets.at(0).toObject().value("browser_download_url").toString();
    } else {
        info.downloadUrl = info.htmlUrl;
    }

    // Determine if newer
    info.available = (!latestTag.isEmpty() && latestTag != currentVersion_);

    emit updateCheckCompleted(info);
}

} // namespace nexus::core::diagnostics
