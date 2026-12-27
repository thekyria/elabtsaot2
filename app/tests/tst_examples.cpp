// The example projects in app/examples/: they load, their power flows solve,
// and their scenarios stay stable or not as described.

#include "testsupport.h"

#include "bus.h"
#include "emulatorhw.h"
#include "importerexporter.h"
#include "moteurlapack.h"
#include "moteurrenard.h"
#include "powersystem.h"
#include "pwsmappermodel.h"
#include "scenarioset.h"
#include "simulator_sw.h"

#include <QtTest> // IWYU pragma: keep
#include <QObject>

#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <string>
#include <vector>

using namespace elabtsaot;
using namespace elabtsaot::testsupport;

class TestExamples : public QObject {
  Q_OBJECT

 private slots:
  void examplesLoadAndSolve_data();
  void examplesLoadAndSolve();
  void examplesStability_data();
  void wscc9PowerFlow();
  void examplesStability();
};

void TestExamples::examplesLoadAndSolve_data() {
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
void TestExamples::examplesLoadAndSolve() {
  QFETCH(QString const, name);
  QFETCH(int const, buses);
  QFETCH(int const, generators);
  QFETCH(int const, scenarios);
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

void TestExamples::examplesStability_data() {
  QTest::addColumn<QString>("name");
  // Per scenario, how many generators lose synchronism
  QTest::addColumn<QString>("unstable");
  QTest::newRow("5-bus") << "5-bus" << "0 0 0";
  QTest::newRow("18-bus") << "18-bus" << "0";
  QTest::newRow("59-bus, fault cleared after 0.6 s") << "59-bus" << "1";
  QTest::newRow("9-bus, fault cleared after 83 ms") << "9-bus" << "0";
}

// The software simulator finds the stability the examples describe
void TestExamples::examplesStability() {
  QFETCH(QString const, name);
  QFETCH(QString const, unstable);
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
void TestExamples::wscc9PowerFlow() {
  Powersystem pws("example", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample("9-bus", pws, scs));
  struct Solution { unsigned int bus; double V; double degrees; };
  std::array<Solution, 9> const published{{
      {1, 1.040, 0.0}, {2, 1.025, 9.3}, {3, 1.025, 4.7},
      {4, 1.026, -2.2}, {5, 0.996, -4.0}, {6, 1.013, -3.7},
      {7, 1.026, 3.7}, {8, 1.016, 0.7}, {9, 1.032, 2.0}}};
  for (auto const& ref : published) {
    Bus const* bus = nullptr;
    QCOMPARE(pws.getBus(ref.bus, bus), 0);
    double const degrees = bus->theta * 180 / std::numbers::pi;
    qInfo("bus %u: V %.4f, angle %.2f degrees", ref.bus, bus->V, degrees);
    QVERIFY(std::abs(bus->V - ref.V) <= 5e-4);
    QVERIFY(std::abs(degrees - ref.degrees) <= 0.05);
  }
}

QTEST_GUILESS_MAIN(TestExamples)
#include "tst_examples.moc"
