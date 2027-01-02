/*!
\file usagestats.h
\brief Counts which views are opened, and sends the counts to PostHog

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federale de Lausanne

Counting is on unless the user turned it off, but nothing is recorded or sent
before the user has seen the notice (UsageStatsDialog). Events wait in a file
until the server has accepted them, so that use without a network is counted
too. Without a project key, as in any build but the released package, nothing
happens.
*/

#ifndef USAGESTATS_H
#define USAGESTATS_H

#include <QJsonArray>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;

namespace elabtsaot {

class UsageStats : public QObject {
  Q_OBJECT

 public:

  static constexpr int MAX_WAITING = 1000; //!< Events kept; the oldest go first
  static constexpr int MAX_BATCH = 100;    //!< Events sent in one request

  //! \param folder where the events wait; \param key the PostHog project key
  UsageStats(QString folder, QString key, QUrl server, QObject* parent = nullptr);

  //! The one of the application: this build's key, PostHog's EU server
  /*!
    Needs the organization and application names of QCoreApplication.
  */
  static UsageStats* forApplication(QObject* parent);

  //! Whether there is a project key; if not, there is nothing to tell the user
  bool available() const;

  //! Whether the user has seen the notice and closed it
  bool answered() const;

  //! Whether the user left counting on; on, unless they turned it off
  bool enabled() const;

  //! Store the user's answer. Off deletes what was not sent yet.
  void setEnabled(bool on);

  //! Count an event; \param view the view concerned, if any
  void record(QString const& event, QString const& view = QString());

  //! Send the waiting events, unless a request is already on its way
  void flush();

  //! Number of events not sent yet
  int waiting() const;

 private:

  bool counting() const;
  QString queueFile() const;
  QJsonArray readQueue() const;
  void writeQueue(QJsonArray const& events) const;
  void sent(QNetworkReply* reply, QJsonArray const& batch);

  QString _folder;
  QString _key;
  QUrl _server;
  QNetworkAccessManager* _network;
  QNetworkReply* _pending = nullptr;

};

} // namespace elabtsaot

#endif // USAGESTATS_H
