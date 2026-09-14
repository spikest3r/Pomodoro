// Telemetry sender
// olehsheremeta.com 2026
// Sends ping with name of the entry to track count of events

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include <QString>
#include <string>
#include <QSettings>

void SendAnalyticsPing(QString data, QString notify)
{
    QSettings settings("spikest3r","PomodoroTimerApp");
    bool optOut = settings.value("telemetryOptOut", false).toBool();
    if(optOut) return;

    QUrl url("https://analytics.olehsheremeta.com/");

    QJsonObject jsonObject;
    jsonObject["name"] = "pomodoro_v1.3.1_" + data;
    jsonObject["notify"] = (notify == "true");
    
    QJsonDocument jsonDoc(jsonObject);
    QByteArray jsonData = jsonDoc.toJson(QJsonDocument::Compact);

    QNetworkAccessManager *manager = new QNetworkAccessManager();

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Origin", "https://olehsheremeta.com");

    QNetworkReply *reply = manager->post(request, jsonData);

    QObject::connect(reply, &QNetworkReply::finished, [reply, manager]() {
        if (reply->error() == QNetworkReply::NoError) {
            int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            qDebug() << "Received HTTP status code:" << statusCode;
        } else {
            qDebug() << "HttpSendRequestA failed.";
        }

        reply->deleteLater();
        manager->deleteLater();
    });
}
