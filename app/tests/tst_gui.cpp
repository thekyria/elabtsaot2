// The editors, on Qt's offscreen platform.

#include "testsupport.h"

#include "aboutdialog.h"
#include "crashreportsdialog.h"
#include "powersystem.h"
#include "powersystemeditor.h"
#include "resultsrequesteditor.h"
#include "scenario.h"
#include "scenarioset.h"
#include "schematiceditor.h"
#include "tdengine.h"
#include "tdresultsbank.h"
#include "versioninfo.h"

#include <QtTest> // IWYU pragma: keep
#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPointF>
#include <QPushButton>
#ifdef ELABTSAOT2_CYUSB
#include <QRegularExpression>
#endif
#include <QTransform>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QTreeWidgetItem>

#include <cmath>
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
  void panFollowsMouseZoomedOut();
  void aboutShowsVersionsAndNotices();
  void crashReportsAnswers();
  void crashReportsTextNotCut();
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

// Panning (Alt + drag) keeps the point under the mouse, also zoomed out.
// The viewer used to scale before translating, which made each mouse move
// multiply the offset by (1 - 1/scale): -3 at the 0.25 zoom-out limit.
void TestGui::panFollowsMouseZoomedOut() {
  Powersystem pws = threeBusSystem();
  PowersystemEditor editor(&pws, nullptr, nullptr);
  editor.show();
  auto* schematic = editor.findChild<SchematicEditor*>();
  QVERIFY(schematic != nullptr);
  for (int k = 0; k != 40; ++k) schematic->zoomOut();
  // Once painted at the 0.25 zoom-out limit, the inverse scales by 4
  QTRY_VERIFY(std::abs(schematic->inverseTransform().m11() - 4.0) < 1e-9);
  QVERIFY(schematic->isInvertible());
  constexpr QPointF start(100, 100);
  QPointF const model = schematic->inverseTransform().map(start);

  QKeyEvent altDown(QEvent::KeyPress, Qt::Key_Alt, Qt::AltModifier);
  QApplication::sendEvent(schematic, &altDown);
  QMouseEvent press(QEvent::MouseButtonPress, start, start, Qt::LeftButton, Qt::LeftButton, Qt::AltModifier);
  QApplication::sendEvent(schematic, &press);
  constexpr QPointF moved(140, 120);
  for (int k = 0; k != 20; ++k) {
    QPointF const at = (k % 2 == 0) ? moved : moved + QPointF(1, 1);
    QMouseEvent move(QEvent::MouseMove, at, at, Qt::NoButton, Qt::LeftButton, Qt::AltModifier);
    QApplication::sendEvent(schematic, &move);
  }
  QMouseEvent last(QEvent::MouseMove, moved, moved, Qt::NoButton, Qt::LeftButton, Qt::AltModifier);
  QApplication::sendEvent(schematic, &last);
  QMouseEvent release(QEvent::MouseButtonRelease, moved, moved, Qt::LeftButton, Qt::NoButton, Qt::AltModifier);
  QApplication::sendEvent(schematic, &release);
  QKeyEvent altUp(QEvent::KeyRelease, Qt::Key_Alt, Qt::NoModifier);
  QApplication::sendEvent(schematic, &altUp);
  schematic->repaint();

  // The model point that was under the mouse at the press is under it now
  QPointF const now = schematic->inverseTransform().map(moved);
  QVERIFY2(std::abs(now.x() - model.x()) < 1e-3 && std::abs(now.y() - model.y()) < 1e-3,
           qPrintable(QStringLiteral("model point (%1, %2), now under the mouse (%3, %4)")
                          .arg(model.x()).arg(model.y()).arg(now.x()).arg(now.y())));
}

// Help > About shows both versions, the license and the third-party notices
void TestGui::aboutShowsVersionsAndNotices() {
  AboutDialog const dialog;
  auto const* versions = dialog.findChild<QLabel*>("versions");
  auto const* license = dialog.findChild<QTextBrowser*>("license");
  auto const* notices = dialog.findChild<QTextBrowser*>("notices");
  if (versions == nullptr || license == nullptr || notices == nullptr)
    QFAIL("The dialog is missing a page");
  QVERIFY(versions->text().contains(versioninfo::application()));
  // With CyUSB (the Windows builds), the version the DLL reports
  QString const cyusb = QString::fromStdString(versioninfo::cyusb());
#ifdef ELABTSAOT2_CYUSB
  QVERIFY2(QRegularExpression("^\\d+\\.\\d+\\.\\d+$").match(cyusb).hasMatch(),
           qPrintable(cyusb));
  QVERIFY(versions->text().contains("CyUSB library: " + cyusb));
#else
  QVERIFY(cyusb.isEmpty());
  QVERIFY(versions->text().contains("CyUSB library: not built in"));
#endif
  QVERIFY(license->toPlainText().contains("MIT License"));
  QVERIFY(notices->toPlainText().contains("Qwt"));
  QVERIFY(notices->toPlainText().contains("CyAPI"));
}

// Only the two buttons are an answer. Enter does not agree, and closing the
// dialog, also with Escape, changes nothing.
void TestGui::crashReportsAnswers() {
  auto answersAfter = [](auto const& act) {
    CrashReportsDialog dialog(CrashReportsDialog::Answer::NONE);
    QSignalSpy const answers(&dialog, &CrashReportsDialog::answered);
    dialog.show();
    act(dialog);
    QString all;
    for (auto const& arguments : answers)
      all += arguments.at(0).toBool() ? "yes " : "no ";
    return dialog.isVisible() ? QString("still open") : all;
  };
  auto click = [](char const* button) {
    return [button](CrashReportsDialog& dialog) {
      dialog.findChild<QPushButton*>(button)->click();
    };
  };
  QCOMPARE(answersAfter(click("send")), QString("yes "));
  QCOMPARE(answersAfter(click("doNotSend")), QString("no "));
  auto press = [](Qt::Key key) {
    return [key](CrashReportsDialog& dialog) {
      QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
      QApplication::sendEvent(&dialog, &event);
    };
  };
  QCOMPARE(answersAfter(press(Qt::Key_Return)), QString("no "));
  QCOMPARE(answersAfter(press(Qt::Key_Escape)), QString());
  QCOMPARE(answersAfter([](auto& dialog) { dialog.close(); }), QString());
}

// The user has to see all that a report contains before agreeing
void TestGui::crashReportsTextNotCut() {
  CrashReportsDialog dialog(CrashReportsDialog::Answer::NONE);
  dialog.show();
  auto const* text = dialog.findChild<QLabel*>("explanation");
  if (text == nullptr) QFAIL("The dialog has no explanation");
  QVERIFY(text->height() >= text->heightForWidth(text->width()));
}

QTEST_MAIN(TestGui)
#include "tst_gui.moc"
