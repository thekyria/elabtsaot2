// The editors, on Qt's offscreen platform.

#include "testsupport.h"

#include "powersystem.h"
#include "powersystemeditor.h"
#include "resultsrequesteditor.h"
#include "scenario.h"
#include "scenarioset.h"
#include "schematiceditor.h"
#include "tdengine.h"
#include "tdresultsbank.h"

#include <QtTest> // IWYU pragma: keep
#include <QApplication>
#include <QObject>
#include <QString>
#include <QTreeWidget>
#include <QTreeWidgetItem>

#include <map>
#include <vector>

using namespace elabtsaot;
using namespace elabtsaot::testsupport;

namespace {

using GenFlags = std::map<unsigned int, bool>;

// An engine whose stability check gives the results it is told to
class FakeEngine : public TDEngine {
 public:
  explicit FakeEngine(Powersystem const* pws)
      : TDEngine(pws, "fake", 0.01, nullptr) {}
  int result = 0;
  std::vector<GenFlags> flags;

 private:
  bool do_isEngineCompatible(Scenario const& /*sce*/) const override { return true; }
  int do_simulate(Scenario const& /*sce*/, TDResults& /*res*/) override { return 1; }
  int do_checkStability(std::vector<Scenario> const& /*scenarios*/,
                        std::vector<GenFlags>& genStable,
                        std::vector<std::map<unsigned int, double>>* /*time*/) override {
    genStable = flags;
    return result;
  }
};

}  // namespace

class TestGui : public QObject {
  Q_OBJECT

 private slots:
  void stabilityShownPerScenario();
  void editElementNeedsSelection();
};

// Only a scenario that was checked is shown as stable
void TestGui::stabilityShownPerScenario() {
  Powersystem const pws = threeBusSystem();
  ScenarioSet scs;
  scs.scenarios.resize(3);
  FakeEngine fake(&pws);
  TDEngine* engine = &fake;
  TDResultsBank bank;
  ResultsRequestEditor editor(&scs, engine, &bank);
  editor.updateScenariosSlot();
  auto* tree = editor.findChild<QTreeWidget*>();
  QVERIFY(tree != nullptr);
  QTreeWidgetItem* root = tree->topLevelItem(0);
  QVERIFY(root != nullptr);
  QCOMPARE(root->childCount(), 3);
  auto shown = [root](int scenario) { return root->child(scenario)->text(7); };

  fake.flags = {{{1, true}, {2, true}}, {{1, true}, {2, false}}, {}};
  editor.checkStabilitySlot();
  QCOMPARE(shown(0), QString("STABLE"));
  QCOMPARE(shown(1), QString("UNSTABLE"));
  QCOMPARE(shown(2), QString("NOT CHECKED"));

  // When the whole check fails, the earlier results do not stay on display
  fake.result = 1;
  editor.checkStabilitySlot();
  for (int k = 0; k != 3; ++k) QCOMPARE(shown(k), QString("NOT CHECKED"));
}

// "Edit element" with nothing selected in the schematic does nothing
void TestGui::editElementNeedsSelection() {
  Powersystem pws = threeBusSystem();
  PowersystemEditor editor(&pws, nullptr, nullptr);
  editor.show();
  editor.activateWindow();
  QTRY_VERIFY(editor.isActiveWindow());
  auto* schematic = editor.findChild<SchematicEditor*>();
  QVERIFY(schematic != nullptr);
  schematic->setFocus();
  QTRY_VERIFY(schematic->hasFocus());
  QVERIFY(schematic->selected().isEmpty());
  editor.editElement();
}

QTEST_MAIN(TestGui)
#include "tst_gui.moc"
