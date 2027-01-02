// Import and export: power system, schematic, mapping, scenario and results
// files, and the XML stream reader.

#include "testsupport.h"

#include "atom.h"
#include "branch.h"
#include "bus.h"
#include "emulatorhw.h"
#include "event.h"
#include "generator.h"
#include "importerexporter.h"
#include "load.h"
#include "moteurlapack.h"
#include "powersystem.h"
#include "pwsmappermodel.h"
#include "pwsmappermodelelement.h"
#include "pwsmodel.h"
#include "pwsmodelelement.h"
#include "pwsschematicmodel.h"
#include "scenario.h"
#include "scenarioset.h"
#include "tdresults.h"
#include "xmlstreamhandler.h"

#include <QtTest> // IWYU pragma: keep
#include <QBuffer>
#include <QChar>
#include <QDir>
#include <QFileInfo>
#include <QObject>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

using namespace elabtsaot;
using namespace elabtsaot::testsupport;

namespace {

size_t elementCount(PwsModel const& mdl) {
  return mdl.busElements_size() + mdl.branchElements_size() +
         mdl.genElements_size() + mdl.loadElements_size();
}

// Records the calls XmlStreamHandler::parse makes, ignoring blank text
class RecordingHandler : public XmlStreamHandler {
 public:
  QStringList calls;
 protected:
  bool startElement(QString const& qName) override {
    calls << "start " + qName;
    return true;
  }
  bool endElement(QString const& qName) override {
    calls << "end " + qName;
    return true;
  }
  bool characters(QString const& ch) override {
    if (!ch.trimmed().isEmpty()) calls << "text " + ch.trimmed();
    return true;
  }
};

QByteArray readAll(QString const& path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return {};
  return file.readAll();
}

}  // namespace

class TestIo : public QObject {
  Q_OBJECT

 private slots:
  void powersystemXmlRoundTrip();
  void powersystemXmlRejectsInvalidFile();
  void powersystemXmlWrongIds_data();
  void powersystemXmlWrongIds();
  void powersystemXmlWithoutElements();
  void xmlStreamHandlerEvents();
  void schematicXmlRoundTrip();
  void mappingXmlRoundTrip();
  void mappingIntertabVerticalBranches();
  void scenarioSetXmlRoundTrip();
  void exportsHandleBadAndLongPaths();
  void resultsDigest();
  void resultsDataRoundTrip();
  void resultsWithoutDataExport();
  void powersystemLogBranchFlows();
};

void TestIo::powersystemXmlRoundTrip() {
  Powersystem pws = threeBusSystem();
  // Distinct values for every bus field, so that a swapped field shows
  Bus* bus = pws.getBus(size_t(2));
  bus->Gsh = 0.011;
  bus->Bsh = 0.022;
  bus->baseKV = 132;
  bus->theta = -0.05;
  pws.getBranch(size_t(0))->Xratio = 0.98;
  pws.getBranch(size_t(0))->Xshift = 0.01;
  pws.getBranch(size_t(1))->status = false;
  QCOMPARE(pws.validate(), 0);

  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  std::string const path = dir.filePath("pws.xml").toStdString();
  QCOMPARE(io::exportPowersystem(path, &pws), 0);

  Powersystem back("empty", 1, 1);
  QCOMPARE(io::importPowersystem(path, &back), 0);

  QCOMPARE(back.name, pws.name);
  QCOMPARE(back.baseS, pws.baseS);
  QCOMPARE(back.baseF, pws.baseF);
  QCOMPARE(back.getBusCount(), pws.getBusCount());
  QCOMPARE(back.getBranchCount(), pws.getBranchCount());
  QCOMPARE(back.getGenCount(), pws.getGenCount());
  QCOMPARE(back.getLoadCount(), pws.getLoadCount());
  for (size_t k = 0; k != pws.getBusCount(); ++k) {
    Bus const* x = pws.getBus(k);
    Bus const* y = back.getBus(k);
    QCOMPARE(y->extId, x->extId);
    QCOMPARE(y->name, x->name);
    QCOMPARE(y->type, x->type);
    QCOMPARE(y->Gsh, x->Gsh);
    QCOMPARE(y->Bsh, x->Bsh);
    QCOMPARE(y->baseKV, x->baseKV);
    QCOMPARE(y->P, x->P);
    QCOMPARE(y->Q, x->Q);
    QCOMPARE(y->V, x->V);
    QCOMPARE(y->theta, x->theta);
  }
  for (size_t k = 0; k != pws.getBranchCount(); ++k) {
    Branch const* x = pws.getBranch(k);
    Branch const* y = back.getBranch(k);
    QCOMPARE(y->extId, x->extId);
    QCOMPARE(y->status, x->status);
    QCOMPARE(y->fromBusExtId, x->fromBusExtId);
    QCOMPARE(y->toBusExtId, x->toBusExtId);
    QCOMPARE(y->R, x->R);
    QCOMPARE(y->X, x->X);
    QCOMPARE(y->Bfrom, x->Bfrom);
    QCOMPARE(y->Bto, x->Bto);
    QCOMPARE(y->Xratio, x->Xratio);
    QCOMPARE(y->Xshift, x->Xshift);
  }
  QCOMPARE(back.getGenerator(size_t(0))->busExtId,
           pws.getGenerator(size_t(0))->busExtId);
}

void TestIo::powersystemXmlRejectsInvalidFile() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  QString const path = dir.filePath("pws.xml");
  QCOMPARE(io::exportPowersystem(path.toStdString(), &pws), 0);

  // The file as written passes the schema
  QCOMPARE(io::validateSchema(":/xml_schemas/powersystem.xsd", path.toStdString()), 0);

  // A non-numeric base frequency does not
  QFile file(path);
  QVERIFY(file.open(QIODevice::ReadOnly));
  QByteArray const xml = file.readAll();
  file.close();
  QByteArray broken = xml;
  broken.replace("<baseFreq> 50.000000000000 </baseFreq>", "<baseFreq> fifty </baseFreq>");
  QVERIFY(broken != xml);
  QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
  file.write(broken);
  file.close();
  QCOMPARE(io::validateSchema(":/xml_schemas/powersystem.xsd", path.toStdString()), 1);
  Powersystem back("unchanged", 1, 1);
  QCOMPARE(io::importPowersystem(path.toStdString(), &back), 1);
  QCOMPARE(back.name, std::string("unchanged"));

  // Neither do a missing element, malformed XML or a missing file
  QByteArray missing = xml;
  missing.replace("<baseFreq> 50.000000000000 </baseFreq>", "");
  QVERIFY(missing != xml);
  QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
  file.write(missing);
  file.close();
  QCOMPARE(io::validateSchema(":/xml_schemas/powersystem.xsd", path.toStdString()), 1);

  QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
  file.write(xml.left(xml.size() / 2));
  file.close();
  QCOMPARE(io::validateSchema(":/xml_schemas/powersystem.xsd", path.toStdString()), 1);

  QCOMPARE(io::validateSchema(":/xml_schemas/powersystem.xsd",
                              dir.filePath("none.xml").toStdString()), 1);
}

void TestIo::powersystemXmlWrongIds_data() {
  QTest::addColumn<QByteArray>("element");
  QTest::addColumn<QByteArray>("field");
  QTest::addColumn<QByteArray>("id");
  QTest::addColumn<int>("result");
  // An element on a bus that the file does not have
  QTest::newRow("branch from") << QByteArray("<branch>") << QByteArray("fromBusExtId")
                               << QByteArray("99") << 3;
  QTest::newRow("branch to") << QByteArray("<branch>") << QByteArray("toBusExtId")
                             << QByteArray("99") << 3;
  QTest::newRow("generator") << QByteArray("<generator>") << QByteArray("busExtId")
                             << QByteArray("99") << 3;
  QTest::newRow("load") << QByteArray("<load>") << QByteArray("busExtId")
                        << QByteArray("99") << 3;
  // Ids that do not fit an unsigned int are read as 0
  QTest::newRow("negative id") << QByteArray("<branch>") << QByteArray("extId")
                               << QByteArray("-1") << 0;
  QTest::newRow("huge id") << QByteArray("<branch>") << QByteArray("extId")
                           << QByteArray("99999999999999999999") << 0;
}

// The schema allows these files. Found by fuzzing (app/fuzz/).
void TestIo::powersystemXmlWrongIds() {
  QFETCH(QByteArray const, element);
  QFETCH(QByteArray const, field);
  QFETCH(QByteArray const, id);
  QFETCH(int const, result);

  Powersystem pws = threeBusSystem();
  Load load;
  load.extId = 1;
  load.busExtId = 3;
  pws.addLoad(load);
  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  QString const path = dir.filePath("pws.xml");
  QCOMPARE(io::exportPowersystem(path.toStdString(), &pws), 0);

  // Change the field in the first such element
  QByteArray xml = readAll(path);
  QByteArray const startTag = "<" + field + ">";
  auto const begin = xml.indexOf(startTag, xml.indexOf(element)) + startTag.size();
  auto const end = xml.indexOf("</" + field + ">", begin);
  QVERIFY(begin > startTag.size() && end > begin);
  xml.replace(begin, end - begin, id);
  QFile file(path);
  QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
  file.write(xml);
  file.close();

  Powersystem back("unchanged", 1, 1);
  QCOMPARE(io::importPowersystem(path.toStdString(), &back), result);
  if (result == 0)
    QCOMPARE(back.getBr_extId(0), 0U);
  else
    QCOMPARE(back.name, std::string("unchanged"));
}

void TestIo::powersystemXmlWithoutElements() {
  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  std::string const path = dir.filePath("pws.xml").toStdString();
  Powersystem const pws("nothing in it", 100, 50);
  QCOMPARE(io::exportPowersystem(path, &pws), 0);
  Powersystem back = threeBusSystem();
  QCOMPARE(io::importPowersystem(path, &back), 0);
  QCOMPARE(back.getBusCount(), size_t(0));
}

void TestIo::xmlStreamHandlerEvents() {
  QByteArray xml =
      "<?xml version=\"1.0\"?>\n"
      "<a xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n"
      "  <b> 1.5 </b>\n"
      "  <c><d>x &amp; y</d></c>\n"
      "</a>\n";
  QBuffer buffer(&xml);
  RecordingHandler handler;
  QVERIFY(handler.parse(&buffer));
  QCOMPARE(handler.calls, QStringList() << "start a" << "start b" << "text 1.5"
                                        << "end b" << "start c" << "start d"
                                        << "text x & y" << "end d" << "end c"
                                        << "end a");

  QByteArray broken = "<a>\n  <b>1</c>\n</a>\n";
  QBuffer brokenBuffer(&broken);
  RecordingHandler brokenHandler;
  QVERIFY(!brokenHandler.parse(&brokenBuffer));
  QVERIFY2(brokenHandler.errorString().contains("line 2"),
           qPrintable(brokenHandler.errorString()));
}

void TestIo::schematicXmlRoundTrip() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  PwsSchematicModel smd(&pws);
  QCOMPARE(smd.init(), 0);
  QVERIFY(elementCount(smd) > 0);

  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  QString const first = dir.filePath("first.xml"), second = dir.filePath("second.xml");
  QCOMPARE(io::exportSchematic(first.toStdString(), &smd), 0);
  PwsSchematicModel back;
  QCOMPARE(io::importSchematic(first.toStdString(), &back), 0);
  QCOMPARE(elementCount(back), elementCount(smd));
  QCOMPARE(io::exportSchematic(second.toStdString(), &back), 0);
  QCOMPARE(readAll(second), readAll(first));
}

void TestIo::mappingXmlRoundTrip() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(1), 0);
  PwsMapperModel mmd(&pws, &emuhw);
  QCOMPARE(mmd.init(), 0);
  QVERIFY(elementCount(mmd) > 0);
  mmd.autoMapping();

  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  QString const first = dir.filePath("first.xml"), second = dir.filePath("second.xml");
  QCOMPARE(io::exportMapping(first.toStdString(), &mmd), 0);
  QVERIFY(readAll(first).contains("<mapped> 1 </mapped>"));
  PwsMapperModel back(&pws, &emuhw);
  QCOMPARE(back.init(), 0);
  QCOMPARE(io::importMapping(first.toStdString(), &back, &emuhw, &pws), 0);
  QCOMPARE(io::exportMapping(second.toStdString(), &back), 0);
  QCOMPARE(readAll(second), readAll(first));
}

// Vertical branches between two slices: mapper positions with an odd tab and
// an even row and column. Which emulator branch (embr) of the atom they use
// depends on where the atom is in the grid.
void TestIo::mappingIntertabVerticalBranches() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(2), 0);
  PwsMapperModel mmd(&pws, &emuhw);
  QCOMPARE(mmd.init(), 0);
  size_t rows = 0, cols = 0;
  emuhw.sliceSet[0].ana.size(rows, cols);
  QVERIFY(rows >= 3 && cols >= 3);
  int const top = static_cast<int>(rows) - 1, last = static_cast<int>(cols) - 1;

  // Put branch 1 at atom (row, col) between slices 0 and 1, and return the
  // embr it gets, or -1 if getElementMapping fails. The position is set
  // directly: mapComponent() would also need the buses to be mapped.
  PwsMapperModelElement* br = mmd.element(PWSMODELELEMENTTYPE_BR, 1);
  QVERIFY(br != nullptr);
  auto embrAt = [&](int row, int col) {
    br->tab = 1;
    br->row = 2 * row;
    br->col = 2 * col;
    br->mapped = true;
    int tab = 0, r = 0, c = 0;
    size_t embr = 0;
    if (mmd.getElementMapping(PWSMODELELEMENTTYPE_BR, 1, &tab, &r, &c, &embr) != 0)
      return -1;
    return static_cast<int>(embr);
  };
  QCOMPARE(embrAt(top, 1), static_cast<int>(EMBRPOS_U));  // top row
  QCOMPARE(embrAt(1, last), static_cast<int>(EMBRPOS_R)); // last column
  QCOMPARE(embrAt(1, 0), static_cast<int>(EMBRPOS_L));    // first column
  QCOMPARE(embrAt(0, 0), static_cast<int>(EMBRPOS_L));    // bottom-left corner
  QCOMPARE(embrAt(0, 1), static_cast<int>(EMBRPOS_D));    // bottom row
  QCOMPARE(embrAt(1, 1), -1); // inside the grid: no such branch
}

void TestIo::scenarioSetXmlRoundTrip() {
  ScenarioSet scs;
  scs.set_id(7);
  scs.set_name("faults");
  scs.set_description("two scenarios");
  Scenario a(1, "branch fault", "fault on branch 2, then trip");
  a.set_startTime(0);
  a.set_stopTime(2.5);
  a.insertEvent(Event("fault", 0.1, EVENT_ELEMENT_TYPE_BRANCH, 2,
                      EVENT_EVENTTYPE_BRFAULT, true, 0.5));
  a.insertEvent(Event("trip", 0.2, EVENT_ELEMENT_TYPE_BRANCH, 2,
                      EVENT_EVENTTYPE_BRTRIP, true));
  Scenario b(2, "generator trip", "", false);
  b.set_stopTime(5);
  b.insertEvent(Event("trip", 1.0, EVENT_ELEMENT_TYPE_GEN, 1,
                      EVENT_EVENTTYPE_GENTRIP, true));
  scs.scenarios.push_back(a);
  scs.scenarios.push_back(b);

  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  QString const first = dir.filePath("first.xml"), second = dir.filePath("second.xml");
  QCOMPARE(io::exportScenarioSet(first.toStdString(), &scs), 0);
  ScenarioSet back;
  QCOMPARE(io::importScenarioSet(first.toStdString(), &back), 0);
  QCOMPARE(back.scenarios.size(), size_t(2));
  QCOMPARE(back.scenarios[0].getEventSetSize(), size_t(2));
  QCOMPARE(back.serialize(), scs.serialize());
  QCOMPARE(io::exportScenarioSet(second.toStdString(), &back), 0);
  QCOMPARE(readAll(second), readAll(first));
}

void TestIo::exportsHandleBadAndLongPaths() {
  Powersystem const pws = threeBusSystem();
  QTemporaryDir const dir;
  QVERIFY(dir.isValid());

  // A file that cannot be created gives an error code, not a crash
  std::string const missing = dir.filePath("no/such/dir/pws.xml").toStdString();
  QVERIFY(io::exportPowersystem(missing, &pws) != 0);
  QVERIFY(io::exportScenarioSet(missing, nullptr) != 0);

  // A 230-character path: longer than the 200-byte buffer the exporters
  // used to copy into, shorter than Windows' 260-character MAX_PATH
  constexpr int fileLength = 60;
  int const subLength = 230 - int(dir.path().size()) - fileLength - 6;
  QVERIFY(subLength > 0);
  QString const sub = QString(subLength, QChar('d'));
  QVERIFY(QDir(dir.path()).mkdir(sub));
  QString const path =
      dir.filePath(sub + "/" + QString(fileLength, QChar('f')) + ".xml");
  QCOMPARE(path.size(), 230);
  QCOMPARE(io::exportPowersystem(path.toStdString(), &pws), 0);
  Powersystem back("empty", 1, 1);
  QCOMPARE(io::importPowersystem(path.toStdString(), &back), 0);
  QCOMPARE(back.getBusCount(), pws.getBusCount());
}

// The digest of an example's results, from its power system and scenario.
// Without solving the power flow: its results, such as angles that are zero
// up to rounding, are not the same to the last digit on every platform.
void TestIo::resultsDigest() {
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample(QStringLiteral("9-bus"), pws, scs, false));
  QVERIFY(!scs.scenarios.empty());
  TDResults const res(&pws, &scs.scenarios.front());
  // The same as the SHA-1 class the application had until 2.1.0 computes
  QCOMPARE(QString::fromStdString(res.sha1Digest()),
           QStringLiteral("3CBCC77D E769B054 113203E9 1112E17C C097BBC7 \n"));

  // A results file keeps it
  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  std::string const file = dir.filePath(QStringLiteral("9-bus.res")).toStdString();
  QCOMPARE(io::exportTDResults(file, &res), 0);
  TDResults back;
  QCOMPARE(io::importTDResults(file, &back), 0);
  QCOMPARE(QString::fromStdString(back.sha1Digest()),
           QString::fromStdString(res.sha1Digest()));

  // and so does a file exported from imported results
  std::string const again = dir.filePath(QStringLiteral("again.res")).toStdString();
  QCOMPARE(io::exportTDResults(again, &back), 0);
  TDResults backAgain;
  QCOMPARE(io::importTDResults(again, &backAgain), 0);
  QCOMPARE(QString::fromStdString(backAgain.sha1Digest()),
           QString::fromStdString(res.sha1Digest()));
}

// Results data survives an export and an import, to the 9 decimals written
void TestIo::resultsDataRoundTrip() {
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample(QStringLiteral("9-bus"), pws, scs, false));
  TDResults res(&pws, &scs.scenarios.front());
  std::vector<bool> const exists = res.dataExists();
  QVERIFY(exists.size() >= 3);
  // Three columns of 1000 rows, the others without data
  constexpr size_t rows = 1000;
  for (size_t k = 0; k != exists.size(); ++k) {
    QCOMPARE(res.set_dataExists(k, k < 3), 0);
    std::vector<double> column(k < 3 ? rows : 0);
    for (size_t m = 0; m != column.size(); ++m)
      column[m] = static_cast<double>(k) + static_cast<double>(m) / 7.0;
    QCOMPARE(res.set_data(k, column), 0);
  }

  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  std::string const file = dir.filePath(QStringLiteral("data.res")).toStdString();
  QCOMPARE(io::exportTDResults(file, &res), 0);
  TDResults back;
  QCOMPARE(io::importTDResults(file, &back), 0);
  std::vector<std::vector<double> > const data = back.data();
  QCOMPARE(data.size(), size_t(3));
  for (size_t k = 0; k != data.size(); ++k) {
    QCOMPARE(QString::fromStdString(back.names().at(k)),
             QString::fromStdString(res.names().at(k)));
    QCOMPARE(data[k].size(), rows);
    for (size_t m = 0; m != rows; ++m)
      QVERIFY(std::abs(data[k][m] - res.data().at(k).at(m)) < 1e-9);
  }
}

// Results without any data column export as a header and an empty data
// section (the export used to write about 2^31 empty lines)
void TestIo::resultsWithoutDataExport() {
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample(QStringLiteral("9-bus"), pws, scs, false));
  TDResults res(&pws, &scs.scenarios.front());
  std::vector<bool> const exists = res.dataExists();
  for (size_t k = 0; k != exists.size(); ++k)
    QCOMPARE(res.set_dataExists(k, false), 0);

  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  QString const file = dir.filePath(QStringLiteral("empty.res"));
  QCOMPARE(io::exportTDResults(file.toStdString(), &res), 0);
  QVERIFY(QFileInfo(file).size() < 1024);
}

// The log has one line per branch, with a value under each of the headers
void TestIo::powersystemLogBranchFlows() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  QCOMPARE(MoteurLapack().solvePowerFlow(pws), 0);
  std::ostringstream log;
  QCOMPARE(io::logPowerSystem(pws, log), 0);

  QStringList const lines = QString::fromStdString(log.str()).split('\n');
  auto line = std::find_if(lines.cbegin(), lines.cend(),
                           [](QString const& l) { return l.contains("P_f"); });
  QVERIFY(line != lines.cend());
  QCOMPARE(line->simplified(), QString("Id from to P_f Q_f P_t Q_t I_f I_t"));

  for (size_t k = 0; k != pws.getBranchCount(); ++k) {
    ++line;
    QVERIFY(line != lines.cend());
    Branch const* br = pws.getBranch(k);
    QStringList const cells = line->mid(1).simplified().split(' ');
    QCOMPARE(static_cast<int>(cells.size()), 9);
    QCOMPARE(cells[0].toUInt(), br->extId);
    QCOMPARE(cells[1].toInt(), br->fromBusExtId);
    QCOMPARE(cells[2].toInt(), br->toBusExtId);
    // The branch loses active power: R*|I|^2, with nothing in its shunts
    double const loss = cells[3].toDouble() + cells[5].toDouble();
    QVERIFY(loss > 0);
    // |S| = |V|*|I| at the from end; the log has five decimals
    Bus const* from = pws.getBus(static_cast<size_t>(pws.getBus_intId(br->fromBusExtId)));
    QVERIFY(std::abs(std::hypot(cells[3].toDouble(), cells[4].toDouble())
                     - from->V * cells[7].toDouble()) < 1e-4);
  }
  // The next line ends the list
  ++line;
  QVERIFY(line != lines.cend() && line->isEmpty());
}

QTEST_GUILESS_MAIN(TestIo)
#include "tst_io.moc"
