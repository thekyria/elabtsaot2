// Counting and sending usage statistics, against a server on this computer.
// Uses settings and a folder of its own, not the application's.

#include "usagestats.h"
#include "usagestatsdialog.h"

#include <QtTest> // IWYU pragma: keep
#include <qtestsupport_core.h> // QTest::qWait
#include <QApplication>
#include <QByteArray>
#include <QCoreApplication>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QList>
#include <QObject>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QUrl>

using namespace elabtsaot;

namespace {

// Answers each request with the given status, and keeps the request bodies
class FakeServer : public QTcpServer {
  Q_OBJECT
 public:
  FakeServer() {
    connect(this, &QTcpServer::newConnection, this, &FakeServer::serve);
    listen(QHostAddress::LocalHost);
  }
  QUrl url() const {
    return QUrl(QStringLiteral("http://127.0.0.1:%1/batch/").arg(serverPort()));
  }
  int status = 200;
  QList<QJsonObject> bodies;

 private:
  void serve() {
    QTcpSocket* socket = nextPendingConnection();
    auto* request = new QByteArray();
    connect(socket, &QTcpSocket::readyRead, this, [this, socket, request]{
      request->append(socket->readAll());
      auto const end = request->indexOf("\r\n\r\n");
      if (end < 0) return;
      QByteArray const head = request->left(end).toLower();
      auto const at = head.indexOf("content-length:") + 15;
      auto const length = head.mid(at, head.indexOf('\r', at) - at).trimmed().toInt();
      if (request->size() < end + 4 + length) return;
      bodies << QJsonDocument::fromJson(request->mid(end + 4)).object();
      request->clear();
      socket->write("HTTP/1.1 " + QByteArray::number(status) +
                    " X\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
      socket->disconnectFromHost();
    });
    connect(socket, &QObject::destroyed, this, [request]{ delete request; });
    connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
  }
};

} // namespace

class TestUsageStats : public QObject {
  Q_OBJECT

 private slots:
  void initTestCase();
  void init();
  void cleanupTestCase();
  void nothingWithoutKeyOrNotice();
  void sentInBatches();
  void keptUntilAccepted();
  void offDeletes();
  void closingTheNoticeKeepsTheSetting();
  void noticeNotCut();
};

void TestUsageStats::initTestCase() {
  QCoreApplication::setOrganizationName("ELAB EPFL");
  QCoreApplication::setApplicationName("elab-tsaot-test-usage");
}

void TestUsageStats::init() { QSettings().clear(); }

void TestUsageStats::cleanupTestCase() { QSettings().clear(); }

void TestUsageStats::nothingWithoutKeyOrNotice() {
  QTemporaryDir const folder;
  FakeServer const server;
  UsageStats noKey(folder.path(), QString(), server.url());
  noKey.setEnabled(true);
  noKey.record("app_started");
  QCOMPARE(noKey.waiting(), 0);

  QSettings().clear();
  UsageStats notSeen(folder.path(), "key", server.url());
  QVERIFY(notSeen.enabled()); // on by default
  notSeen.record("app_started");
  notSeen.flush();
  QCOMPARE(notSeen.waiting(), 0);
  QVERIFY(server.bodies.isEmpty());
}

void TestUsageStats::sentInBatches() {
  QTemporaryDir const folder;
  FakeServer const server;
  UsageStats stats(folder.path(), "key", server.url());
  stats.setEnabled(true);
  for (int k = 0; k != UsageStats::MAX_BATCH + 1; ++k)
    stats.record("view_opened", "mapper");
  stats.flush();
  QTRY_COMPARE(stats.waiting(), 0);
  QCOMPARE(server.bodies.size(), 2);
  QCOMPARE(server.bodies.at(0).value("api_key").toString(), QString("key"));
  QCOMPARE(server.bodies.at(0).value("batch").toArray().size(), UsageStats::MAX_BATCH);
  QJsonObject const event = server.bodies.at(1).value("batch").toArray().at(0).toObject();
  QCOMPARE(event.value("event").toString(), QString("view_opened"));
  QVERIFY(!event.value("distinct_id").toString().isEmpty());
  QVERIFY(!event.value("uuid").toString().isEmpty());
  QVERIFY(!event.value("timestamp").toString().isEmpty());
  QJsonObject const properties = event.value("properties").toObject();
  QCOMPARE(properties.value("view").toString(), QString("mapper"));
  QCOMPARE(properties.value("$process_person_profile").toBool(true), false);
}

// Through a server error and a restart; a malformed batch is dropped
void TestUsageStats::keptUntilAccepted() {
  QTemporaryDir const folder;
  FakeServer server;
  server.status = 503;
  {
    UsageStats stats(folder.path(), "key", server.url());
    stats.setEnabled(true);
    stats.record("app_started");
    stats.flush();
    QTRY_COMPARE(server.bodies.size(), 1);
    QTest::qWait(100);
    QCOMPARE(stats.waiting(), 1);
  }
  server.status = 200;
  UsageStats stats(folder.path(), "key", server.url());
  stats.flush();
  QTRY_COMPARE(stats.waiting(), 0);
  QCOMPARE(server.bodies.at(1), server.bodies.at(0)); // same uuid and time

  server.status = 400;
  stats.record("app_started");
  stats.flush();
  QTRY_COMPARE(stats.waiting(), 0);
}

void TestUsageStats::offDeletes() {
  QTemporaryDir const folder;
  FakeServer const server;
  UsageStats stats(folder.path(), "key", server.url());
  stats.setEnabled(true);
  stats.record("app_started");
  stats.setEnabled(false);
  QCOMPARE(stats.waiting(), 0);
  QVERIFY(!QSettings().contains("usageStats/installationId"));
  stats.record("app_started");
  QCOMPARE(stats.waiting(), 0);
}

void TestUsageStats::closingTheNoticeKeepsTheSetting() {
  for (bool const on : {true, false}) {
    for (char const* button : {"on", "off", static_cast<char const*>(nullptr)}) {
      UsageStatsDialog dialog(on);
      QSignalSpy const answers(&dialog, &UsageStatsDialog::answered);
      dialog.show();
      if (button != nullptr) dialog.findChild<QPushButton*>(button)->click();
      else dialog.reject();
      QCOMPARE(answers.size(), 1);
      bool const expected = button == nullptr ? on : QString(button) == "on";
      QCOMPARE(answers.at(0).at(0).toBool(), expected);
    }
  }
}

// The user has to see all that is collected
void TestUsageStats::noticeNotCut() {
  UsageStatsDialog dialog(true);
  dialog.show();
  auto const* text = dialog.findChild<QLabel*>("explanation");
  if (text == nullptr) QFAIL("The dialog has no explanation");
  QVERIFY(text->height() >= text->heightForWidth(text->width()));
}

QTEST_MAIN(TestUsageStats)
#include "tst_usagestats.moc"
