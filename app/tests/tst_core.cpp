// Tests for the non-GUI core: power flow and power system XML import/export.
// The power systems are built in code, so the tests need no data files.

#include "powersystem.h"
#include "moteurrenard.h"
#include "moteurlapack.h"
#include "importerexporter.h"
#include "pwsschematicmodel.h"
#include "pwsmappermodel.h"
#include "emulatorhw.h"
#include "scenarioset.h"
#include "scenario.h"
#include "event.h"
#include "xmlstreamhandler.h"
#include "auxiliary.h"
#include "simulator_sw.h"
#include "tdresults.h"
#include "atom.h"
#include "branch.h"
#include "bus.h"
#include "generator.h"
#include "load.h"
#include "pwsmappermodelelement.h"
#include "pwsmodel.h"
#include "pwsmodelelement.h"
#include "ssengine.h"
#include "tdresultsidentifier.h"

#include <QBuffer>

#include <QTemporaryDir>
#include <QtTest> // IWYU pragma: keep
#include <QChar>
#include <QDir>
#include <QFileInfo>
#include <QObject>

#include <algorithm>
#include <cmath>
#include <complex>
#include <memory>
#include <array>
#include <numbers>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

using namespace elabtsaot;
using cplx = std::complex<double>;

namespace {

const double kTol = 1e-6;

std::unique_ptr<SSEngine> makeEngine(QString const& name) {
  if (name == "renard") return std::unique_ptr<SSEngine>(new MoteurRenard());
  return std::unique_ptr<SSEngine>(new MoteurLapack());
}

Bus makeBus(unsigned int extId, int type, double P, double Q, double V) {
  Bus bus;
  bus.extId = extId;
  bus.name = "bus" + std::to_string(extId);
  bus.type = type;
  bus.P = P;
  bus.Q = Q;
  bus.V = V;
  return bus;
}

Branch makeBranch(unsigned int extId, int from, int to, double R, double X,
                  double B) {
  Branch br;
  br.extId = extId;
  br.fromBusExtId = from;
  br.toBusExtId = to;
  br.R = R;
  br.X = X;
  br.Bfrom = B / 2;
  br.Bto = B / 2;
  return br;
}

// Slack bus 1 feeding a load of 0.5 + j0.2 pu at bus 2 over one line.
Powersystem twoBusSystem() {
  Powersystem pws("two bus", 100, 50);
  pws.addBus(makeBus(1, BUSTYPE_SLACK, 0, 0, 1.0));
  pws.addBus(makeBus(2, BUSTYPE_PQ, -0.5, -0.2, 1.0));
  pws.addBranch(makeBranch(1, 1, 2, 0.01, 0.1, 0));
  Load load;
  load.extId = 1;
  load.busExtId = 2;
  pws.addLoad(load);
  return pws;
}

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

// A meshed three-bus system: slack bus 1 at 1.0 pu, PV bus 2 producing
// 0.4 pu at 1.02 pu, and a load of 0.8 + j0.3 pu at bus 3.
Powersystem threeBusSystem() {
  Powersystem pws("three bus", 100, 50);
  pws.addBus(makeBus(1, BUSTYPE_SLACK, 0, 0, 1.0));
  pws.addBus(makeBus(2, BUSTYPE_PV, 0.4, 0, 1.02));
  pws.addBus(makeBus(3, BUSTYPE_PQ, -0.8, -0.3, 1.0));
  pws.addBranch(makeBranch(1, 1, 2, 0.02, 0.06, 0.06));
  pws.addBranch(makeBranch(2, 1, 3, 0.08, 0.24, 0.05));
  pws.addBranch(makeBranch(3, 2, 3, 0.06, 0.18, 0.04));
  Generator gen;
  gen.extId = 1;
  gen.busExtId = 2;
  pws.addGen(gen);
  return pws;
}

// threeBusSystem() made dynamic: a second generator at the slack bus, heavy
// enough to act almost like an infinite bus, and a load at bus 3 (constant
// impedance by default; 0 makes it constant power). Both generators use
// 'model'. The power flow is solved.
Powersystem dynamicThreeBusSystem(int model, double loadExponent = 2) {
  Powersystem pws = threeBusSystem();
  Generator slackGen;
  slackGen.extId = 2;
  slackGen.busExtId = 1;
  pws.addGen(slackGen);
  Load load;
  load.extId = 1;
  load.busExtId = 3;
  load.Vexpa = loadExponent;
  load.Vexpb = loadExponent;
  pws.addLoad(load);
  for (size_t k = 0; k != pws.getGenCount(); ++k) {
    Generator* gen = pws.getGenerator(k);
    gen->model = model;
    gen->M = gen->extId == 2 ? 1000 : 10;
    gen->xd = 1.8;
    gen->xq = 1.7;
    gen->xd_1 = 0.3;
    gen->xq_1 = 0.3;
    gen->Td0_1 = 8;
    gen->Tq0_1 = 0.4;
  }
  pws.validate();
  MoteurLapack().solvePowerFlow(pws);
  return pws;
}

// Three-phase fault on branch 3 at its bus 2 end, the terminal of generator 1
Scenario terminalFault(double on, double off, double stop) {
  Scenario sce;
  sce.set_stopTime(stop);
  sce.insertEvent(Event("fault on", on, EVENT_ELEMENT_TYPE_BRANCH, 3,
                        EVENT_EVENTTYPE_BRFAULT, true, 0, 1e-3, 1e-3));
  sce.insertEvent(Event("fault off", off, EVENT_ELEMENT_TYPE_BRANCH, 3,
                        EVENT_EVENTTYPE_BRFAULT, false, 0));
  return sce;
}

// Simulates 'sce' and returns time, then angle and speed of every generator,
// then the real and imaginary voltage of every bus
std::vector<std::vector<double>> simulate(Powersystem const& pws,
                                          Scenario const& sce) {
  std::vector<TDResultIdentifier> ids;
  TDResultIdentifier id{};
  id.elementType = TDRESULTS_OTHER;
  id.variable = TDRESULTS_TIME;
  ids.push_back(id);
  for (size_t k = 0; k != pws.getGenCount(); ++k) {
    id.elementType = TDRESULTS_GENERATOR;
    id.extId = pws.getGenerator(k)->extId;
    id.variable = TDRESULTS_ANGLE;
    ids.push_back(id);
    id.variable = TDRESULTS_SPEED;
    ids.push_back(id);
  }
  for (size_t k = 0; k != pws.getBusCount(); ++k) {
    id.elementType = TDRESULTS_BUS;
    id.extId = pws.getBus(k)->extId;
    id.variable = TDRESULTS_VOLTAGE_REAL;
    ids.push_back(id);
    id.variable = TDRESULTS_VOLTAGE_IMAG;
    ids.push_back(id);
  }
  TDResults res(ids);
  Simulator_sw sim(&pws, nullptr);
  if (sim.simulate(sce, res) != 0) return {};
  return res.data();
}

// Index of the first sample at time 't' (after an event, the sample before it)
size_t sampleAt(std::vector<double> const& time, double t) {
  auto it = std::find_if(time.begin(), time.end(),
                         [t](double x) { return std::abs(x - t) < 1e-9; });
  return static_cast<size_t>(it - time.begin());
}

// Project file of the example 'name' in app/examples/
std::string exampleProject(QString const& name) {
  return QStringLiteral(ELABTSAOT2_EXAMPLES_DIR "/%1/%1.etp").arg(name)
      .toStdString();
}

// Loads the example 'name': its power system, validated and, unless 'solve'
// is false, with the power flow solved, and its scenarios. Returns false if
// any step fails.
bool loadExample(QString const& name, Powersystem& pws, ScenarioSet& scs,
                 bool solve = true) {
  std::string pwsFile, schFile, mapFile, scsFile;
  return io::importProject(exampleProject(name), pwsFile, schFile, mapFile,
                           scsFile) == 0
      && io::importPowersystem(pwsFile, &pws) == 0 && pws.validate() == 0
      && (!solve || MoteurLapack().solvePowerFlow(pws) == 0)
      && io::importScenarioSet(scsFile, &scs) == 0;
}

}  // namespace

class TestCore : public QObject {
  Q_OBJECT

 private slots:
  void powerFlowTwoBus_data();
  void powerFlowTwoBus();
  void powerFlowPvBus_data();
  void powerFlowPvBus();
  void powerFlowEnginesAgree();
  void powersystemXmlRoundTrip();
  void powersystemXmlRejectsInvalidFile();
  void xmlStreamHandlerEvents();
  void schematicXmlRoundTrip();
  void mappingXmlRoundTrip();
  void mappingIntertabVerticalBranches();
  void scenarioSetXmlRoundTrip();
  void eventDoubleArgOrder();
  void exportsHandleBadAndLongPaths();
  void scenarioTsaCompatibility();
  void dec2binDigits();
  void simulatorSwSteadyState_data();
  void simulatorSwSteadyState();
  void simulatorSwRegression_data();
  void simulatorSwRegression();
  void simulatorSwCriticalClearingTime_data();
  void simulatorSwCriticalClearingTime();
  void simulatorSwConstantPowerLoad_data();
  void simulatorSwConstantPowerLoad();
  void simulatorSwCompatibility();
  void simulatorSwZeroFaultImpedance_data();
  void simulatorSwZeroFaultImpedance();
  void deleteBusRecursive();
  void examplesLoadAndSolve_data();
  void examplesLoadAndSolve();
  void examplesStability_data();
  void wscc9PowerFlow();
  void examplesStability();
  void simulatorSwMatches2012();
  void sha1Digest_data();
  void sha1Digest();
  void sha1DigestStopsAtNull();
  void resultsDigest();
};

void TestCore::powerFlowTwoBus_data() {
  QTest::addColumn<QString>("engine");
  QTest::newRow("renard") << "renard";
  QTest::newRow("lapack") << "lapack";
}

void TestCore::powerFlowTwoBus() {
  QFETCH(QString, engine);
  Powersystem pws = twoBusSystem();
  QCOMPARE(pws.validate(), 0);
  QCOMPARE(makeEngine(engine)->solvePowerFlow(pws), 0);
  QCOMPARE(pws.status(), static_cast<int>(PWSSTATUS_PF));

  Bus const* slack = pws.getBus(size_t(0));
  Bus const* load = pws.getBus(size_t(1));
  QVERIFY(std::abs(slack->V - 1.0) < kTol);
  QVERIFY(std::abs(slack->theta) < kTol);
  QVERIFY(std::abs(load->P - -0.5) < kTol);
  QVERIFY(std::abs(load->Q - -0.2) < kTol);
  QVERIFY(load->V < 1.0);
  QVERIFY(load->theta < 0.0);

  // Check the solution against the line equations directly
  cplx V1 = std::polar(slack->V, slack->theta);
  cplx V2 = std::polar(load->V, load->theta);
  cplx I12 = (V1 - V2) / cplx(0.01, 0.1);
  cplx S1 = V1 * std::conj(I12);
  cplx S2 = V2 * std::conj(-I12);
  QVERIFY(std::abs(S2 - cplx(-0.5, -0.2)) < kTol);
  QVERIFY(std::abs(S1 - cplx(slack->P, slack->Q)) < kTol);
  // The slack bus covers the load plus the line losses R*|I|^2
  QVERIFY(std::abs(slack->P + load->P - 0.01 * std::norm(I12)) < kTol);

  // The load takes the solved bus power
  Load const* pLoad = pws.getLoad(size_t(0));
  QVERIFY(std::abs(pLoad->Pdemand - 0.5) < kTol);
  QVERIFY(std::abs(pLoad->Qdemand - 0.2) < kTol);
}

void TestCore::powerFlowPvBus_data() {
  powerFlowTwoBus_data();
}

void TestCore::powerFlowPvBus() {
  QFETCH(QString, engine);
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  QCOMPARE(makeEngine(engine)->solvePowerFlow(pws), 0);

  Bus const* slack = pws.getBus(size_t(0));
  Bus const* pv = pws.getBus(size_t(1));
  Bus const* pq = pws.getBus(size_t(2));
  QVERIFY(std::abs(slack->V - 1.0) < kTol);
  QVERIFY(std::abs(slack->theta) < kTol);
  // A PV bus keeps its active power and voltage magnitude setpoints
  QVERIFY(std::abs(pv->P - 0.4) < kTol);
  QVERIFY2(std::abs(pv->V - 1.02) < kTol,
           qPrintable(QString("PV bus |V| = %1, expected 1.02").arg(pv->V, 0, 'f', 6)));
  QVERIFY(std::abs(pq->P - -0.8) < kTol);
  QVERIFY(std::abs(pq->Q - -0.3) < kTol);
  // Losses are positive and small
  double losses = slack->P + pv->P + pq->P;
  QVERIFY(losses > 0 && losses < 0.1);
  // The generator takes the solved bus power
  QVERIFY(std::abs(pws.getGenerator(size_t(0))->Pgen - 0.4) < kTol);
}

void TestCore::powerFlowEnginesAgree() {
  Powersystem a = threeBusSystem();
  Powersystem b = threeBusSystem();
  QCOMPARE(a.validate(), 0);
  QCOMPARE(b.validate(), 0);
  QCOMPARE(MoteurRenard().solvePowerFlow(a), 0);
  QCOMPARE(MoteurLapack().solvePowerFlow(b), 0);
  for (size_t k = 0; k != a.getBusCount(); ++k) {
    QVERIFY(std::abs(a.getBus(k)->V - b.getBus(k)->V) < kTol);
    QVERIFY(std::abs(a.getBus(k)->theta - b.getBus(k)->theta) < kTol);
  }
}

void TestCore::powersystemXmlRoundTrip() {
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

  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  std::string path = dir.filePath("pws.xml").toStdString();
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

void TestCore::powersystemXmlRejectsInvalidFile() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  QString path = dir.filePath("pws.xml");
  QCOMPARE(io::exportPowersystem(path.toStdString(), &pws), 0);

  // The file as written passes the schema
  QCOMPARE(io::validateSchema(":/xml_schemas/powersystem.xsd", path.toStdString()), 0);

  // A non-numeric base frequency does not
  QFile file(path);
  QVERIFY(file.open(QIODevice::ReadOnly));
  QByteArray xml = file.readAll();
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

void TestCore::xmlStreamHandlerEvents() {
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

// The importers below have no field-by-field comparison: exporting what was
// imported must give the same file again.

void TestCore::schematicXmlRoundTrip() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  PwsSchematicModel smd(&pws);
  QCOMPARE(smd.init(), 0);
  QVERIFY(elementCount(smd) > 0);

  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  QString first = dir.filePath("first.xml"), second = dir.filePath("second.xml");
  QCOMPARE(io::exportSchematic(first.toStdString(), &smd), 0);
  PwsSchematicModel back;
  QCOMPARE(io::importSchematic(first.toStdString(), &back), 0);
  QCOMPARE(elementCount(back), elementCount(smd));
  QCOMPARE(io::exportSchematic(second.toStdString(), &back), 0);
  QCOMPARE(readAll(second), readAll(first));
}

void TestCore::mappingXmlRoundTrip() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(1), 0);
  PwsMapperModel mmd(&pws, &emuhw);
  QCOMPARE(mmd.init(), 0);
  QVERIFY(elementCount(mmd) > 0);
  mmd.autoMapping();

  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  QString first = dir.filePath("first.xml"), second = dir.filePath("second.xml");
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
void TestCore::mappingIntertabVerticalBranches() {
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

void TestCore::scenarioSetXmlRoundTrip() {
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

  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  QString first = dir.filePath("first.xml"), second = dir.filePath("second.xml");
  QCOMPARE(io::exportScenarioSet(first.toStdString(), &scs), 0);
  ScenarioSet back;
  QCOMPARE(io::importScenarioSet(first.toStdString(), &back), 0);
  QCOMPARE(back.scenarios.size(), size_t(2));
  QCOMPARE(back.scenarios[0].getEventSetSize(), size_t(2));
  QCOMPARE(back.serialize(), scs.serialize());
  QCOMPARE(io::exportScenarioSet(second.toStdString(), &back), 0);
  QCOMPARE(readAll(second), readAll(first));
}

// double_arg_1 (fault resistance) and double_arg_2 (fault reactance) keep
// their order through the constructor, the setters and an XML round trip
void TestCore::eventDoubleArgOrder() {
  Event ev("fault", 0.1, EVENT_ELEMENT_TYPE_BRANCH, 2,
           EVENT_EVENTTYPE_BRFAULT, true, 0.5, 0.01, 0.02);
  QCOMPARE(ev.double_arg_1(), 0.01);
  QCOMPARE(ev.double_arg_2(), 0.02);

  Event set;
  set.set_double_arg_1(0.03);
  set.set_double_arg_2(0.04);
  QCOMPARE(set.double_arg_1(), 0.03);
  QCOMPARE(set.double_arg_2(), 0.04);

  ScenarioSet scs;
  Scenario sce;
  sce.set_stopTime(1);
  sce.insertEvent(ev);
  scs.scenarios.push_back(sce);
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  std::string path = dir.filePath("scs.xml").toStdString();
  QCOMPARE(io::exportScenarioSet(path, &scs), 0);
  ScenarioSet back;
  QCOMPARE(io::importScenarioSet(path, &back), 0);
  QCOMPARE(back.scenarios.size(), size_t(1));
  QCOMPARE(back.scenarios[0].getEventSetSize(), size_t(1));
  Event got = back.scenarios[0].getEvent(0);
  QCOMPARE(got.double_arg_1(), 0.01);
  QCOMPARE(got.double_arg_2(), 0.02);
  QCOMPARE(back.serialize(), scs.serialize());
}

void TestCore::exportsHandleBadAndLongPaths() {
  Powersystem pws = threeBusSystem();
  QTemporaryDir dir;
  QVERIFY(dir.isValid());

  // A file that cannot be created gives an error code, not a crash
  std::string missing = dir.filePath("no/such/dir/pws.xml").toStdString();
  QVERIFY(io::exportPowersystem(missing, &pws) != 0);
  QVERIFY(io::exportScenarioSet(missing, nullptr) != 0);

  // A 230-character path: longer than the 200-byte buffer the exporters
  // used to copy into, shorter than Windows' 260-character MAX_PATH
  int const fileLength = 60;
  int const subLength = 230 - int(dir.path().size()) - fileLength - 6;
  QVERIFY(subLength > 0);
  QString sub = QString(subLength, QChar('d'));
  QVERIFY(QDir(dir.path()).mkdir(sub));
  QString path =
      dir.filePath(sub + "/" + QString(fileLength, QChar('f')) + ".xml");
  QCOMPARE(path.size(), 230);
  QCOMPARE(io::exportPowersystem(path.toStdString(), &pws), 0);
  Powersystem back("empty", 1, 1);
  QCOMPARE(io::importPowersystem(path.toStdString(), &back), 0);
  QCOMPARE(back.getBusCount(), pws.getBusCount());
}

void TestCore::scenarioTsaCompatibility() {
  Event faultOn("on", 0.1, EVENT_ELEMENT_TYPE_BRANCH, 2,
                EVENT_EVENTTYPE_BRFAULT, true, 0.5);
  Event faultOff("off", 0.2, EVENT_ELEMENT_TYPE_BRANCH, 2,
                 EVENT_EVENTTYPE_BRFAULT, false);
  Event otherOff("off", 0.2, EVENT_ELEMENT_TYPE_BRANCH, 3,
                 EVENT_EVENTTYPE_BRFAULT, false);

  Scenario empty;
  QVERIFY(!empty.checkTSACompatibility());

  Scenario onOnly;
  onOnly.insertEvent(faultOn);
  QVERIFY(!onOnly.checkTSACompatibility());

  Scenario onOff;
  onOff.insertEvent(faultOn);
  onOff.insertEvent(faultOff);
  QVERIFY(onOff.checkTSACompatibility());

  Scenario wrongOff;
  wrongOff.insertEvent(faultOn);
  wrongOff.insertEvent(otherOff);
  QVERIFY(!wrongOff.checkTSACompatibility());
}

void TestCore::dec2binDigits() {
  QCOMPARE(auxiliary::dec2bin(0), std::string("0"));
  QCOMPARE(auxiliary::dec2bin(1), std::string("1"));
  QCOMPARE(auxiliary::dec2bin(5), std::string("101"));
  QCOMPARE(auxiliary::dec2bin(0x80000000u), "1" + std::string(31, '0'));
  QCOMPARE(auxiliary::dec2bin(0xFFFFFFFFu), std::string(32, '1'));
}

void TestCore::simulatorSwSteadyState_data() {
  QTest::addColumn<int>("model");
  QTest::newRow("classical") << int(GENMODEL_0p0);
  QTest::newRow("1.1") << int(GENMODEL_1p1);
}

// With no event the generators start, and stay, in equilibrium
void TestCore::simulatorSwSteadyState() {
  QFETCH(int, model);
  Powersystem pws = dynamicThreeBusSystem(model);
  QCOMPARE(pws.status(), static_cast<int>(PWSSTATUS_PF));
  Scenario sce;
  sce.set_stopTime(1.0);
  auto data = simulate(pws, sce);
  QCOMPARE(data.size(), size_t(11));
  QCOMPARE(data[0].size(), size_t(101));
  for (size_t g : {1, 3}) {
    for (size_t k = 0; k != data[0].size(); ++k) {
      QVERIFY(std::abs(data[g][k] - data[g][0]) < 1e-9);
      QVERIFY(std::abs(data[g + 1][k]) < 1e-9);
    }
  }
}

void TestCore::simulatorSwRegression_data() {
  QTest::addColumn<int>("model");
  QTest::addColumn<double>("time");
  QTest::addColumn<double>("angle");
  QTest::addColumn<double>("speed");
  // angle in rad, speed as deviation from synchronous in pu
  QTest::newRow("classical, fault cleared")
      << int(GENMODEL_0p0) << 0.3 << 0.331341735687 << 0.007743612728;
  QTest::newRow("classical, 1 s")
      << int(GENMODEL_0p0) << 1.0 << -0.162371895944 << 0.00687617331911;
  QTest::newRow("classical, 2 s")
      << int(GENMODEL_0p0) << 2.0 << 0.133871266021 << 0.00944105841392;
  QTest::newRow("1.1, fault cleared")
      << int(GENMODEL_1p1) << 0.3 << 0.563795045048 << 0.00781975696527;
  QTest::newRow("1.1, 1 s")
      << int(GENMODEL_1p1) << 1.0 << 1.38689854032 << -0.00260936007475;
  QTest::newRow("1.1, 2 s")
      << int(GENMODEL_1p1) << 2.0 << 0.739059475017 << 0.00180823279361;
}

// Generator 1 after a 0.2 s terminal fault, which it survives. The reference
// values come from this code, not from an outside source: the test catches
// changes in the results, it does not prove them right.
void TestCore::simulatorSwRegression() {
  QFETCH(int, model);
  QFETCH(double, time);
  QFETCH(double, angle);
  QFETCH(double, speed);
  Powersystem pws = dynamicThreeBusSystem(model);
  auto data = simulate(pws, terminalFault(0.1, 0.3, 2.0));
  QCOMPARE(data.size(), size_t(11));
  size_t k = sampleAt(data[0], time);
  QVERIFY(k < data[0].size());
  QVERIFY2(std::abs(data[1][k] - angle) < kTol,
           qPrintable(QString::number(data[1][k], 'g', 12)));
  QVERIFY2(std::abs(data[2][k] - speed) < kTol,
           qPrintable(QString::number(data[2][k], 'g', 12)));
}

void TestCore::simulatorSwCriticalClearingTime_data() {
  QTest::addColumn<int>("model");
  QTest::addColumn<double>("lastStable");
  QTest::addColumn<double>("firstUnstable");
  QTest::newRow("classical") << int(GENMODEL_0p0) << 0.578125 << 0.5859375;
  // Was 0.46875 .. 0.4765625 when stability was judged by each machine's
  // angle from 0 rad, which counted the reference machine's own 1 rad
  QTest::newRow("1.1") << int(GENMODEL_1p1) << 0.5859375 << 0.59375;
}

// The critical clearing time of a terminal fault, found by bisection
void TestCore::simulatorSwCriticalClearingTime() {
  QFETCH(int, model);
  QFETCH(double, lastStable);
  QFETCH(double, firstUnstable);
  Powersystem pws = dynamicThreeBusSystem(model);
  Simulator_sw sim(&pws, nullptr);
  std::vector<double> cctMin, cctMax;
  QCOMPARE(sim.checkCCT({terminalFault(0, 1.0, 2.0)}, 0.01, cctMin, cctMax), 0);
  QCOMPARE(cctMin.size(), size_t(1));
  QCOMPARE(cctMin[0], lastStable);
  QCOMPARE(cctMax[0], firstUnstable);
}

void TestCore::simulatorSwConstantPowerLoad_data() {
  QTest::addColumn<int>("model");
  QTest::newRow("classical") << int(GENMODEL_0p0);
  QTest::newRow("1.1") << int(GENMODEL_1p1);
}

// A constant-power load must not keep its bus shorted once a fault clears.
// With the 1.1 model the voltage comes back only partly within 2 s: without a
// voltage regulator the field flux, depressed by the fault, recovers slowly.
void TestCore::simulatorSwConstantPowerLoad() {
  QFETCH(int, model);
  Powersystem pws = dynamicThreeBusSystem(model, 0);
  auto data = simulate(pws, terminalFault(0.1, 0.2, 2.0));
  QCOMPARE(data.size(), size_t(11));
  auto voltage3 = [&data](size_t k) {
    return std::hypot(data[9][k], data[10][k]);
  };
  double during = voltage3(sampleAt(data[0], 0.15));
  double after = voltage3(data[0].size() - 1);
  QVERIFY2(during < 0.1, qPrintable(QString::number(during)));
  QVERIFY2(after > 0.8, qPrintable(QString::number(after)));
  for (double angle : data[1]) QVERIFY(std::abs(angle) < std::numbers::pi);
}

// Bus and branch faults are supported; generator events are not
void TestCore::simulatorSwCompatibility() {
  Powersystem pws = dynamicThreeBusSystem(GENMODEL_0p0);
  Simulator_sw sim(&pws, nullptr);
  QVERIFY(sim.isEngineCompatible(terminalFault(0.1, 0.2, 1.0)));
  Scenario busFault;
  busFault.insertEvent(Event("bus fault", 0.1, EVENT_ELEMENT_TYPE_BUS, 2,
                             EVENT_EVENTTYPE_BUSFAULT, true, 0, 1e-3, 1e-3));
  QVERIFY(sim.isEngineCompatible(busFault));
  Scenario genTrip;
  genTrip.insertEvent(Event("trip", 0.1, EVENT_ELEMENT_TYPE_GEN, 1,
                            EVENT_EVENTTYPE_GENTRIP, true));
  QVERIFY(!sim.isEngineCompatible(genTrip));
}

void TestCore::simulatorSwZeroFaultImpedance_data() {
  QTest::addColumn<bool>("busFault");
  QTest::addColumn<double>("location");  // along the branch, for branch faults
  QTest::newRow("bus fault") << true << 0.0;
  QTest::newRow("branch fault, from end") << false << 0.0;
  QTest::newRow("branch fault, middle") << false << 0.5;
  QTest::newRow("branch fault, to end") << false << 1.0;
}

// A fault with zero resistance and reactance is simulated as one of
// 1e-6 pu (a solid fault), not with infinite admittances: the results are
// the same and finite
void TestCore::simulatorSwZeroFaultImpedance() {
  QFETCH(bool, busFault);
  QFETCH(double, location);
  Powersystem pws = dynamicThreeBusSystem(GENMODEL_0p0);
  auto fault = [&](double z) {
    Scenario sce;
    sce.set_stopTime(1.0);
    unsigned int const type = busFault ? EVENT_ELEMENT_TYPE_BUS
                                       : EVENT_ELEMENT_TYPE_BRANCH;
    unsigned int const event = busFault ? EVENT_EVENTTYPE_BUSFAULT
                                        : EVENT_EVENTTYPE_BRFAULT;
    unsigned int const element = 3;  // bus 3, or branch 3 (bus 2 to bus 3)
    sce.insertEvent(Event("fault on", 0.1, type, element, event, true,
                          location, z, z));
    sce.insertEvent(Event("fault off", 0.2, type, element, event, false,
                          location, z, z));
    return simulate(pws, sce);
  };
  auto const zero = fault(0);
  auto const small = fault(1e-6);
  QCOMPARE(zero.size(), small.size());
  for (size_t v = 0; v != zero.size(); ++v) {
    QCOMPARE(zero[v].size(), small[v].size());
    for (size_t k = 0; k != zero[v].size(); ++k) {
      QVERIFY(std::isfinite(zero[v][k]));
      QCOMPARE(zero[v][k], small[v][k]);
    }
  }
}

// Deleting a bus with recursive set also deletes the branches and generators
// connected to it; bus 1's branches are the first ones in the set
void TestCore::deleteBusRecursive() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.deleteBus(1, false), 2);  // branches still connected
  QCOMPARE(pws.deleteBus(1, true), 0);
  QCOMPARE(static_cast<int>(pws.getBusCount()), 2);
  QCOMPARE(static_cast<int>(pws.getBranchCount()), 1);
  QCOMPARE(pws.getBranch(0)->extId, 3u);
  QCOMPARE(static_cast<int>(pws.getGenCount()), 1);

  Powersystem other = threeBusSystem();
  QCOMPARE(other.deleteBus(2, true), 0);
  QCOMPARE(static_cast<int>(other.getBranchCount()), 1);
  QCOMPARE(other.getBranch(0)->extId, 2u);
  QCOMPARE(static_cast<int>(other.getGenCount()), 0);
}

void TestCore::examplesLoadAndSolve_data() {
  QTest::addColumn<QString>("name");
  QTest::addColumn<int>("buses");
  QTest::addColumn<int>("generators");
  QTest::addColumn<int>("scenarios");
  QTest::newRow("5-bus") << "5-bus" << 5 << 4 << 3;
  QTest::newRow("18-bus") << "18-bus" << 18 << 6 << 1;
  QTest::newRow("59-bus") << "59-bus" << 59 << 11 << 1;
  QTest::newRow("9-bus") << "9-bus" << 9 << 3 << 1;
}

// Each example project names its power system and scenarios (and no
// schematic or mapping); the power system imports and validates, both
// engines solve its power flow and agree, and the scenarios import.
void TestCore::examplesLoadAndSolve() {
  QFETCH(QString, name);
  QFETCH(int, buses);
  QFETCH(int, generators);
  QFETCH(int, scenarios);
  std::string pwsFile, schFile, mapFile, scsFile;
  QCOMPARE(io::importProject(exampleProject(name), pwsFile, schFile, mapFile,
                             scsFile), 0);
  QVERIFY(schFile.empty());
  QVERIFY(mapFile.empty());

  Powersystem a("a", 100, 50);
  QCOMPARE(io::importPowersystem(pwsFile, &a), 0);
  QCOMPARE(static_cast<int>(a.getBusCount()), buses);
  QCOMPARE(static_cast<int>(a.getGenCount()), generators);
  QCOMPARE(a.validate(), 0);
  Powersystem b = a;
  QCOMPARE(MoteurLapack().solvePowerFlow(a), 0);
  QCOMPARE(MoteurRenard().solvePowerFlow(b), 0);
  for (size_t k = 0; k != a.getBusCount(); ++k) {
    QVERIFY(a.getBus(k)->V > 0.8 && a.getBus(k)->V < 1.1);
    QVERIFY(std::abs(a.getBus(k)->V - b.getBus(k)->V) < kTol);
    QVERIFY(std::abs(a.getBus(k)->theta - b.getBus(k)->theta) < kTol);
  }

  // Loading a project in the application also builds the (empty) mapping
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(1), 0);
  PwsMapperModel mmd(&a, &emuhw);
  QCOMPARE(mmd.init(), 0);

  ScenarioSet scs;
  QCOMPARE(io::importScenarioSet(scsFile, &scs), 0);
  QCOMPARE(static_cast<int>(scs.scenarios.size()), scenarios);
}

void TestCore::examplesStability_data() {
  QTest::addColumn<QString>("name");
  // Per scenario, how many generators lose synchronism
  QTest::addColumn<QString>("unstable");
  QTest::newRow("5-bus") << "5-bus" << "0 0 0";
  QTest::newRow("18-bus") << "18-bus" << "0";
  QTest::newRow("59-bus, fault cleared after 0.6 s") << "59-bus" << "1";
  QTest::newRow("9-bus, fault cleared after 83 ms") << "9-bus" << "0";
}

// The software simulator finds the stability the examples describe
void TestCore::examplesStability() {
  QFETCH(QString, name);
  QFETCH(QString, unstable);
  Powersystem pws("example", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample(name, pws, scs));
  Simulator_sw sim(&pws, nullptr);
  std::vector<std::map<unsigned int, bool>> genStable;
  QCOMPARE(sim.checkStability(scs.scenarios, genStable), 0);
  QStringList const expected = unstable.split(' ');
  QCOMPARE(static_cast<int>(genStable.size()), static_cast<int>(expected.size()));
  for (size_t k = 0; k != genStable.size(); ++k) {
    int count = 0;
    for (auto const& gen : genStable[k])
      count += gen.second ? 0 : 1;
    qInfo("%s scenario %zu: %d unstable", qPrintable(name), k, count);
    QCOMPARE(count, expected[static_cast<int>(k)].toInt());
  }
}

// The 9-bus example is the WSCC 9-bus system: its power flow solution is
// published (Anderson and Fouad, Power System Control and Stability), to
// three decimals in voltage and 0.1 degree in angle
void TestCore::wscc9PowerFlow() {
  Powersystem pws("example", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample("9-bus", pws, scs));
  struct Solution { unsigned int bus; double V; double degrees; };
  std::array<Solution, 9> const published{{
      {1, 1.040, 0.0}, {2, 1.025, 9.3}, {3, 1.025, 4.7},
      {4, 1.026, -2.2}, {5, 0.996, -4.0}, {6, 1.013, -3.7},
      {7, 1.026, 3.7}, {8, 1.016, 0.7}, {9, 1.032, 2.0}}};
  for (auto const& ref : published) {
    Bus* bus = nullptr;
    QCOMPARE(pws.getBus(ref.bus, bus), 0);
    double const degrees = bus->theta * 180 / std::numbers::pi;
    qInfo("bus %u: V %.4f, angle %.2f degrees", ref.bus, bus->V, degrees);
    QVERIFY(std::abs(bus->V - ref.V) <= 5e-4);
    QVERIFY(std::abs(degrees - ref.degrees) <= 0.05);
  }
}

// The 59-bus case simulated by the software simulator in May 2012, from
// tests/data/laurent59-2012/ (see its README). Today's results are compared
// with the 2012 ones, and with today's own at 1 s and 5 s, which pins them.
void TestCore::simulatorSwMatches2012() {
  QString const dir = QStringLiteral(ELABTSAOT2_TESTDATA_DIR "/laurent59-2012/");
  Powersystem pws("laurent59", 100, 50);
  QCOMPARE(io::importPowersystem((dir + "laurent59.xml").toStdString(), &pws), 0);
  QCOMPARE(pws.validate(), 0);
  QCOMPARE(MoteurLapack().solvePowerFlow(pws), 0);
  ScenarioSet scs;
  QCOMPARE(io::importScenarioSet((dir + "laurent59_scenarios.xml").toStdString(), &scs), 0);
  QCOMPARE(scs.scenarios.size(), size_t(1));
  TDResults ref;
  QCOMPARE(io::importTDResults((dir + "simu57.res").toStdString(), &ref), 0);

  // Simulate the variables of the 2012 file, in its order: the time, then
  // the angle of each of the 11 generators
  std::vector<TDResultIdentifier> const ids = ref.identifiers();
  QCOMPARE(ids.size(), size_t(12));
  QCOMPARE(ids[0].variable, int(TDRESULTS_TIME));
  TDResults res(ids);
  Simulator_sw sim(&pws, nullptr);
  QCOMPARE(sim.simulate(scs.scenarios[0], res), 0);
  auto const data = res.data();
  auto const refData = ref.data();
  QCOMPARE(data[0].size(), refData[0].size());
  for (size_t k = 0; k != data[0].size(); ++k)
    QVERIFY(std::abs(data[0][k] - refData[0][k]) < 1e-9);

  // Largest angle difference from 2012 up to 'until' seconds. Before the
  // fault they agree to the file's precision; the gap grows after it,
  // because the generators near the fault accelerate differently during it
  // (the cause is not known; the code from before this revival shows the
  // same gap).
  auto worstUntil = [&](double until) {
    double worst = 0;
    for (size_t k = 0; k != data[0].size() && data[0][k] <= until + 1e-9; ++k)
      for (size_t j = 1; j != ids.size(); ++j)
        worst = std::max(worst, std::abs(data[j][k] - refData[j][k]));
    return worst;
  };
  struct Window { double until; double tolerance; };
  for (auto const w : {Window{0.0, 1e-8}, Window{0.3, 0.01}, Window{1.0, 0.12},
                       Window{5.0, 0.35}}) {
    double const worst = worstUntil(w.until);
    qInfo("until %.1f s: largest difference from 2012 %.3g rad", w.until, worst);
    QVERIFY2(worst < w.tolerance, qPrintable(QString::number(worst, 'g', 6)));
  }

  // Today's angles [rad] at 1 s and 5 s
  struct Angles { unsigned int gen; double at1; double at5; };
  std::array<Angles, 11> const today{{
      {1, 0.000031213, 0.000283161},  {7, 0.328966686, 0.344917366},
      {8, 0.444642035, 0.468042982},  {9, 0.911252903, -0.098902586},
      {11, 0.388710837, 0.024255622}, {12, 0.406585911, 0.036879852},
      {19, 0.392937184, 0.393595656}, {28, 0.400122034, 0.429636732},
      {34, 0.371795672, 0.389247377}, {36, 0.239015629, 0.075447507},
      {54, 0.402592538, 0.479948593}}};
  size_t const k1 = sampleAt(data[0], 1.0);
  size_t const k5 = sampleAt(data[0], 5.0);
  QVERIFY(k1 < data[0].size() && k5 < data[0].size());
  for (size_t j = 1; j != ids.size(); ++j) {
    QCOMPARE(ids[j].extId, today.at(j - 1).gen);
    QVERIFY2(std::abs(data[j][k1] - today.at(j - 1).at1) < kTol,
             qPrintable(QStringLiteral("gen %1 at 1 s: %2").arg(ids[j].extId)
                            .arg(data[j][k1], 0, 'g', 12)));
    QVERIFY2(std::abs(data[j][k5] - today.at(j - 1).at5) < kTol,
             qPrintable(QStringLiteral("gen %1 at 5 s: %2").arg(ids[j].extId)
                            .arg(data[j][k5], 0, 'g', 12)));
  }
}

// The SHA-1 digest in the form results files store it: the FIPS 180-1 test
// vectors, the empty string, and one with leading zeros in two of its words,
// which are left out
void TestCore::sha1Digest_data() {
  QTest::addColumn<QString>("input");
  QTest::addColumn<QString>("digest");
  QTest::newRow("abc") << "abc"
      << "A9993E36 4706816A BA3E2571 7850C26C 9CD0D89D \n";
  QTest::newRow("448 bits")
      << "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"
      << "84983E44 1C3BD26E BAAE4AA1 F95129E5 E54670F1 \n";
  QTest::newRow("empty") << ""
      << "DA39A3EE 5E6B4B0D 3255BFEF 95601890 AFD80709 \n";
  QTest::newRow("leading zeros") << "elab-tsaot2 43"
      << "AF7DD1E4 FCDC0BE CF9A2522 30494B9B A78E07 \n";
  // Around the 64-byte block size: 55 bytes still fit the padding in one
  // block, 56 do not, 64 fill a block. Then FIPS 180-1's third vector.
  QTest::newRow("55 bytes") << QString(55, QLatin1Char('a'))
      << "C1C8BBDC 22796E28 C0E15163 D20899B6 5621D65A \n";
  QTest::newRow("56 bytes") << QString(56, QLatin1Char('a'))
      << "C2DB330F 6083854C 99D4B5BF B6E8F29F 201BE699 \n";
  QTest::newRow("64 bytes") << QString(64, QLatin1Char('a'))
      << "98BA82 4B5C1642 7BD7A112 2A5A442A 25EC644D \n";
  QTest::newRow("a million a") << QString(1000000, QLatin1Char('a'))
      << "34AA973C D4C4DAA4 F61EEB2B DBAD2731 6534016F \n";
}

void TestCore::sha1Digest() {
  QFETCH(QString, input);
  QFETCH(QString, digest);
  QCOMPARE(QString::fromStdString(auxiliary::sha1Digest(input.toStdString())),
           digest);
}

// Like the implementation before it, the digest stops at a null character
void TestCore::sha1DigestStopsAtNull() {
  std::string const withNull("abc\0def", 7);
  QCOMPARE(auxiliary::sha1Digest(withNull), auxiliary::sha1Digest("abc"));
}

// The digest of an example's results, from its power system and scenario.
// Without solving the power flow: its results, such as angles that are zero
// up to rounding, are not the same to the last digit on every platform.
void TestCore::resultsDigest() {
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample(QStringLiteral("9-bus"), pws, scs, false));
  QVERIFY(!scs.scenarios.empty());
  TDResults const res(&pws, &scs.scenarios.front());
  // The same as the SHA-1 class the application had until 2.1.0 computes
  QCOMPARE(QString::fromStdString(res.sha1Digest()),
           QStringLiteral("3CBCC77D E769B054 113203E9 1112E17C C097BBC7 \n"));

  // A results file keeps it
  QTemporaryDir dir;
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

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
