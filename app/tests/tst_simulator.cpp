// The software simulator: steady state, reference values, critical clearing
// times, load models, compatibility checks, and results from 2012.

#include "testsupport.h"

#include "bus.h"
#include "event.h"
#include "generator.h"
#include "importerexporter.h"
#include "load.h"
#include "moteurlapack.h"
#include "powersystem.h"
#include "scenario.h"
#include "scenarioset.h"
#include "simulator_sw.h"
#include "tdresults.h"
#include "tdresultsidentifier.h"

#include <QtTest> // IWYU pragma: keep
#include <QObject>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <vector>

using namespace elabtsaot;
using namespace elabtsaot::testsupport;

namespace {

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

}  // namespace

class TestSimulator : public QObject {
  Q_OBJECT

 private slots:
  void simulatorSwSteadyState_data();
  void simulatorSwSteadyState();
  void simulatorSwRegression_data();
  void simulatorSwRegression();
  void simulatorSwCriticalClearingTime_data();
  void simulatorSwCriticalClearingTime();
  void simulatorSwConstantPowerLoad_data();
  void simulatorSwConstantPowerLoad();
  void simulatorSwCompatibility();
  void stabilityCheckLeavesFailedScenarioEmpty();
  void simulatorSwZeroFaultImpedance_data();
  void simulatorSwZeroFaultImpedance();
  void simulatorSwMatches2012();
};

void TestSimulator::simulatorSwSteadyState_data() {
  QTest::addColumn<int>("model");
  QTest::newRow("classical") << int(GENMODEL_0p0);
  QTest::newRow("1.1") << int(GENMODEL_1p1);
}

// With no event the generators start, and stay, in equilibrium
void TestSimulator::simulatorSwSteadyState() {
  QFETCH(int const, model);
  Powersystem const pws = dynamicThreeBusSystem(model);
  QCOMPARE(pws.status(), static_cast<int>(PWSSTATUS_PF));
  Scenario sce;
  sce.set_stopTime(1.0);
  auto data = simulate(pws, sce);
  QCOMPARE(data.size(), size_t(11));
  QCOMPARE(data[0].size(), size_t(101));
  for (size_t const g : {1, 3}) {
    for (size_t k = 0; k != data[0].size(); ++k) {
      QVERIFY(std::abs(data[g][k] - data[g][0]) < 1e-9);
      QVERIFY(std::abs(data[g + 1][k]) < 1e-9);
    }
  }
}

void TestSimulator::simulatorSwRegression_data() {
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
void TestSimulator::simulatorSwRegression() {
  QFETCH(int const, model);
  QFETCH(double const, time);
  QFETCH(double const, angle);
  QFETCH(double const, speed);
  Powersystem const pws = dynamicThreeBusSystem(model);
  auto data = simulate(pws, terminalFault(0.1, 0.3, 2.0));
  QCOMPARE(data.size(), size_t(11));
  size_t const k = sampleAt(data[0], time);
  QVERIFY(k < data[0].size());
  QVERIFY2(std::abs(data[1][k] - angle) < kTol,
           qPrintable(QString::number(data[1][k], 'g', 12)));
  QVERIFY2(std::abs(data[2][k] - speed) < kTol,
           qPrintable(QString::number(data[2][k], 'g', 12)));
}

void TestSimulator::simulatorSwCriticalClearingTime_data() {
  QTest::addColumn<int>("model");
  QTest::addColumn<double>("lastStable");
  QTest::addColumn<double>("firstUnstable");
  QTest::newRow("classical") << int(GENMODEL_0p0) << 0.578125 << 0.5859375;
  // Was 0.46875 .. 0.4765625 when stability was judged by each machine's
  // angle from 0 rad, which counted the reference machine's own 1 rad
  QTest::newRow("1.1") << int(GENMODEL_1p1) << 0.5859375 << 0.59375;
}

// The critical clearing time of a terminal fault, found by bisection
void TestSimulator::simulatorSwCriticalClearingTime() {
  QFETCH(int const, model);
  QFETCH(double const, lastStable);
  QFETCH(double const, firstUnstable);
  Powersystem const pws = dynamicThreeBusSystem(model);
  Simulator_sw sim(&pws, nullptr);
  std::vector<double> cctMin, cctMax;
  QCOMPARE(sim.checkCCT({terminalFault(0, 1.0, 2.0)}, 0.01, cctMin, cctMax), 0);
  QCOMPARE(cctMin.size(), size_t(1));
  QCOMPARE(cctMin[0], lastStable);
  QCOMPARE(cctMax[0], firstUnstable);
}

void TestSimulator::simulatorSwConstantPowerLoad_data() {
  QTest::addColumn<int>("model");
  QTest::newRow("classical") << int(GENMODEL_0p0);
  QTest::newRow("1.1") << int(GENMODEL_1p1);
}

// A constant-power load must not keep its bus shorted once a fault clears.
// With the 1.1 model the voltage comes back only partly within 2 s: without a
// voltage regulator the field flux, depressed by the fault, recovers slowly.
void TestSimulator::simulatorSwConstantPowerLoad() {
  QFETCH(int const, model);
  Powersystem const pws = dynamicThreeBusSystem(model, 0);
  auto data = simulate(pws, terminalFault(0.1, 0.2, 2.0));
  QCOMPARE(data.size(), size_t(11));
  auto voltage3 = [&data](size_t k) {
    return std::hypot(data[9][k], data[10][k]);
  };
  double const during = voltage3(sampleAt(data[0], 0.15));
  double const after = voltage3(data[0].size() - 1);
  QVERIFY2(during < 0.1, qPrintable(QString::number(during)));
  QVERIFY2(after > 0.8, qPrintable(QString::number(after)));
  for (double const angle : data[1]) QVERIFY(std::abs(angle) < std::numbers::pi);
}

// Bus and branch faults are supported; generator events are not
void TestSimulator::simulatorSwCompatibility() {
  Powersystem const pws = dynamicThreeBusSystem(GENMODEL_0p0);
  Simulator_sw const sim(&pws, nullptr);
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

// A scenario that cannot be simulated gets no stability flags, and does not
// keep the others from being checked
void TestSimulator::stabilityCheckLeavesFailedScenarioEmpty() {
  Powersystem const pws = dynamicThreeBusSystem(GENMODEL_0p0);
  Simulator_sw sim(&pws, nullptr);
  Scenario missingBranch;
  missingBranch.insertEvent(Event("fault on", 0.1, EVENT_ELEMENT_TYPE_BRANCH,
                                  9999, EVENT_EVENTTYPE_BRFAULT, true));
  std::vector<std::map<unsigned int, bool>> genStable;
  QCOMPARE(sim.checkStability({missingBranch, terminalFault(0.1, 0.15, 0.5)},
                              genStable), 0);
  QCOMPARE(genStable.size(), size_t(2));
  QVERIFY(genStable[0].empty());
  QCOMPARE(genStable[1].size(), pws.getGenCount());
}

void TestSimulator::simulatorSwZeroFaultImpedance_data() {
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
void TestSimulator::simulatorSwZeroFaultImpedance() {
  QFETCH(bool const, busFault);
  QFETCH(double const, location);
  Powersystem pws = dynamicThreeBusSystem(GENMODEL_0p0);
  auto fault = [&](double z) {
    Scenario sce;
    sce.set_stopTime(1.0);
    unsigned int const type = busFault ? EVENT_ELEMENT_TYPE_BUS
                                       : EVENT_ELEMENT_TYPE_BRANCH;
    unsigned int const event = busFault ? EVENT_EVENTTYPE_BUSFAULT
                                        : EVENT_EVENTTYPE_BRFAULT;
    constexpr unsigned int element = 3;  // bus 3, or branch 3 (bus 2 to bus 3)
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

// The 59-bus case simulated by the software simulator in May 2012, from
// tests/data/laurent59-2012/ (see its README). Today's results are compared
// with the 2012 ones, and with today's own at 1 s and 5 s, which pins them.
void TestSimulator::simulatorSwMatches2012() {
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

QTEST_GUILESS_MAIN(TestSimulator)
#include "tst_simulator.moc"
