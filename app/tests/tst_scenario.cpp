// Scenarios and their events.

#include "event.h"
#include "importerexporter.h"
#include "scenario.h"
#include "scenarioset.h"

#include <QtTest> // IWYU pragma: keep
#include <QObject>
#include <QTemporaryDir>

#include <cstddef>
#include <string>

using namespace elabtsaot;

class TestScenario : public QObject {
  Q_OBJECT

 private slots:
  void eventDoubleArgOrder();
  void scenarioTsaCompatibility();
};

// double_arg_1 (fault resistance) and double_arg_2 (fault reactance) keep
// their order through the constructor, the setters and an XML round trip
void TestScenario::eventDoubleArgOrder() {
  Event const ev("fault", 0.1, EVENT_ELEMENT_TYPE_BRANCH, 2,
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
  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  std::string const path = dir.filePath("scs.xml").toStdString();
  QCOMPARE(io::exportScenarioSet(path, &scs), 0);
  ScenarioSet back;
  QCOMPARE(io::importScenarioSet(path, &back), 0);
  QCOMPARE(back.scenarios.size(), size_t(1));
  QCOMPARE(back.scenarios[0].getEventSetSize(), size_t(1));
  Event const got = back.scenarios[0].getEvent(0);
  QCOMPARE(got.double_arg_1(), 0.01);
  QCOMPARE(got.double_arg_2(), 0.02);
  QCOMPARE(back.serialize(), scs.serialize());
}

void TestScenario::scenarioTsaCompatibility() {
  Event const faultOn("on", 0.1, EVENT_ELEMENT_TYPE_BRANCH, 2,
                EVENT_EVENTTYPE_BRFAULT, true, 0.5);
  Event const faultOff("off", 0.2, EVENT_ELEMENT_TYPE_BRANCH, 2,
                 EVENT_EVENTTYPE_BRFAULT, false);
  Event const otherOff("off", 0.2, EVENT_ELEMENT_TYPE_BRANCH, 3,
                 EVENT_EVENTTYPE_BRFAULT, false);

  Scenario const empty;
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

QTEST_GUILESS_MAIN(TestScenario)
#include "tst_scenario.moc"
