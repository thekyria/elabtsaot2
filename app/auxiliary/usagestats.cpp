#include "usagestats.h"

#include "versioninfo.h"

#include <QByteArray>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLatin1String>
#include <QNetworkAccessManager>
#include <QNetworkProxyFactory>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <QVariant>

#include <chrono>
#include <utility>

#ifndef ELABTSAOT2_POSTHOG_KEY
#define ELABTSAOT2_POSTHOG_KEY ""
#endif

using namespace elabtsaot;

namespace {

constexpr std::chrono::minutes SEND_EVERY{5};
constexpr std::chrono::seconds SEND_TIMEOUT{30};

QString enabledKey(){ return QStringLiteral("usageStats/enabled"); }
QString idKey(){ return QStringLiteral("usageStats/installationId"); }

QString newId(){ return QUuid::createUuid().toString(QUuid::WithoutBraces); }

// A random number for this installation, made when first needed
QString installationId(){
  QSettings settings;
  QString id = settings.value(idKey()).toString();
  if (id.isEmpty()) {
    id = newId();
    settings.setValue(idKey(), id);
  }
  return id;
}

} // namespace

UsageStats::UsageStats(QString folder, QString key, QUrl server, QObject* parent)
    : QObject(parent), _folder(std::move(folder)), _key(std::move(key)),
      _server(std::move(server)),
      _network(new QNetworkAccessManager(this)){
  if (!available()) return;
  auto* timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, &UsageStats::flush);
  timer->start(SEND_EVERY);
}

UsageStats* UsageStats::forApplication(QObject* parent){
  // The proxy that Windows is set up with, if any
  QNetworkProxyFactory::setUseSystemConfiguration(true);
  return new UsageStats(
      QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
          + QStringLiteral("/usage"),
      // Not QStringLiteral: CI looks for the key in the executable
      QString::fromLatin1(ELABTSAOT2_POSTHOG_KEY),
      QUrl(QStringLiteral("https://eu.i.posthog.com/batch/")), parent);
}

bool UsageStats::available() const { return !_key.isEmpty(); }

bool UsageStats::answered() const { return QSettings().contains(enabledKey()); }

bool UsageStats::enabled() const {
  return QSettings().value(enabledKey(), true).toBool();
}

bool UsageStats::counting() const {
  return available() && answered() && enabled();
}

void UsageStats::setEnabled(bool on){
  QSettings settings;
  settings.setValue(enabledKey(), on);
  if (on) return;
  if (_pending != nullptr) _pending->abort();
  settings.remove(idKey());
  QFile::remove(queueFile());
}

void UsageStats::record(QString const& event, QString const& view){

  if (!counting()) return;

  QJsonObject properties{
    {"$process_person_profile", false}, // no profile of a person
    {"$geoip_disable", true},           // no location from the IP address
    {"version", QString::fromLatin1(versioninfo::application())},
    {"os", QSysInfo::prettyProductName()}
  };
  if (!view.isEmpty()) properties.insert("view", view);

  QJsonArray events = readQueue();
  events.append(QJsonObject{
    {"uuid", newId()},
    {"event", event},
    {"distinct_id", installationId()},
    {"timestamp", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
    {"properties", properties}
  });
  while (events.size() > MAX_WAITING) events.removeFirst();
  writeQueue(events);
}

void UsageStats::flush(){

  if (!counting() || _pending != nullptr) return;

  QJsonArray const events = readQueue();
  if (events.isEmpty()) return;
  QJsonArray batch;
  for (int k = 0; k != events.size() && k != MAX_BATCH; ++k)
    batch.append(events.at(k));

  QNetworkRequest request(_server);
  request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
  request.setTransferTimeout(
      static_cast<int>(std::chrono::milliseconds(SEND_TIMEOUT).count()));
  QJsonObject const body{{"api_key", _key}, {"batch", batch}};
  _pending = _network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
  connect(_pending, &QNetworkReply::finished, this,
          [this, reply = _pending, batch]{ sent(reply, batch); });
}

void UsageStats::sent(QNetworkReply* reply, QJsonArray const& batch){

  _pending = nullptr;
  reply->deleteLater();

  int const status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  bool const accepted = reply->error() == QNetworkReply::NoError;
  // A batch the server finds malformed would be refused for ever: drop it
  bool const malformed = status == 400;
  if (!accepted && !malformed) return; // it stays for the next time

  QSet<QString> done;
  for (QJsonValue const event : batch)
    done.insert(event.toObject().value("uuid").toString());
  // The queue may have changed while the request was on its way
  QJsonArray left;
  for (QJsonValue const event : readQueue())
    if (!done.contains(event.toObject().value("uuid").toString()))
      left.append(event);
  writeQueue(left);

  if (accepted && !left.isEmpty()) flush();
}

int UsageStats::waiting() const { return static_cast<int>(readQueue().size()); }

QString UsageStats::queueFile() const {
  return _folder + QStringLiteral("/events.json");
}

// A missing or broken file is an empty queue
QJsonArray UsageStats::readQueue() const {
  QFile file(queueFile());
  if (!file.open(QIODevice::ReadOnly)) return {};
  return QJsonDocument::fromJson(file.readAll()).array();
}

// Losing counts is no reason to bother the user, so errors are ignored
void UsageStats::writeQueue(QJsonArray const& events) const {
  if (!QDir().mkpath(_folder)) return;
  QSaveFile file(queueFile());
  if (!file.open(QIODevice::WriteOnly)) return;
  file.write(QJsonDocument(events).toJson(QJsonDocument::Compact));
  file.commit();
}
