// The emulator hardware model: mapping, fitting and encoding a power system.
// None of it needs the hardware.

#include "testsupport.h"

#include "atom.h"
#include "branch.h"
#include "bus.h"
#include "dac.h"
#include "emulator.h"
#include "emulatorbranch.h"
#include "emulatorhw.h"
#include "encoder.h"
#include "node.h"
#include "potentiometer.h"
#include "powersystem.h"
#include "pwsmappermodel.h"
#include "pwsmappermodelelement.h"
#include "pwsmodelelement.h"
#include "scenarioset.h"
#include "slice.h"

#include <QtTest> // IWYU pragma: keep
#include <QObject>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace elabtsaot;
using namespace elabtsaot::testsupport;

namespace elabtsaot {

// Sets the state that an emulator only reaches with the devices connected
struct EmulatorTestAccess {
  static void setState(Emulator& emu, EmulatorState state) { emu._state = state; }
};

}  // namespace elabtsaot

namespace {

// The hardware model at compile time. If one of these functions could no
// longer be evaluated by the compiler, this file would not compile.
static_assert(DAC(DAC_DEF_TAP, DAC_DEF_RESOLUTION, DAC_DEF_OUTMIN, DAC_DEF_OUTMAX).out() == 2.5);
static_assert(DAC(0, 12, 0, 5).tap_max() == 4095);
static_assert(Potentiometer::parallel_r(100, 100) == 50);
static_assert(Potentiometer::r_from_tap(0) == POTENTIOMETER_RW);
static_assert(Potentiometer::r_from_tap(256) == POTENTIOMETER_RW + POTENTIOMETER_RAB);
static_assert(Potentiometer::r_from_tap(257) < 0);  // no such tap
static_assert(Potentiometer(0U).r() == POTENTIOMETER_RW);
static_assert(Potentiometer().isAchievable(5000) && !Potentiometer().isAchievable(50));
static_assert(Node().pot_current_tap(true) == POTENTIOMETER_DEFTAPVALUE);
static_assert(EmulatorBranch().pot_far_tap_max() == 256);

// val as a signed fixed-point word (see encoder::detail::form_word)
consteval int32_t fixedPoint(double val, size_t totalBits, size_t decimalBits) {
  int32_t word = 0;
  if (encoder::detail::form_word(val, totalBits, decimalBits, true, &word) != 0)
    throw "invalid fixed-point format";
  return word;
}
static_assert(fixedPoint(1.5, 13, 10) == 1536);
static_assert(fixedPoint(-1, 13, 10) == 0x1C00);     // two's complement
static_assert(fixedPoint(100, 13, 10) == 0xFFF);     // saturates
static_assert(fixedPoint(-100, 13, 10) == 0x1000);

// Buses 1 and 2, with branch 1 from bus 'from' to bus 'to'
Powersystem oneBranchSystem(int from, int to) {
  Powersystem pws("one branch", 100, 50);
  pws.addBus(makeBus(1, BUSTYPE_SLACK, 0, 0, 1.0));
  pws.addBus(makeBus(2, BUSTYPE_PQ, 0, 0, 1.0));
  pws.addBranch(makeBranch(1, from, to, 0, 0.1, 0));
  return pws;
}

// Maps 'emu' onto four slices, as if they were connected
bool mapOnFourSlices(Emulator& emu) {
  bool const ok = emu.emuhw()->init(4) == 0 && emu.mmd()->init() == 0
      && emu.mmd()->autoMapping() == 0;
  EmulatorTestAccess::setState(emu, EMU_STATE_SLCDEVASSIGNED);
  return ok && emu.validateMapping() == 0;
}

// Sets the mapper position of an element without the checks of mapComponent()
void place(PwsMapperModel& mmd, int type, unsigned int extId, int tab, int row,
           int col) {
  PwsMapperModelElement* el = mmd.element(type, extId);
  el->tab = tab;
  el->row = row;
  el->col = col;
  el->mapped = true;
}

}  // namespace

class TestEmulator : public QObject {
  Q_OBJECT

 private slots:
  void dacGainUsesDacCalibration();
  void calibrateChecksSliceCount();
  void dacSetOut_data();
  void dacSetOut();
  void potentiometerTapFromResistance();
  void mapperHintsSkipFloatingLink_data();
  void mapperHintsSkipFloatingLink();
  void mappingOnFloatingLinkIsInvalid();
  void removeElementMissingFromModel();
  void fittingOfExamplesIsValid_data();
  void fittingOfExamplesIsValid();
  void fittingRejectsUnfittedSystem();
  void fittingRejectsBranchOutOfRange();
  void fittingRejectsGeneratorOutOfRange();
};

void TestEmulator::dacSetOut_data() {
  QTest::addColumn<double>("out");
  QTest::addColumn<bool>("force");
  QTest::addColumn<int>("result");
  QTest::addColumn<unsigned int>("tap");
  QTest::addColumn<bool>("isSet");

  QTest::newRow("within range") << 7.0 << false << 0 << 12U << true;
  QTest::newRow("within range, force") << 7.0 << true << 0 << 12U << true;
  QTest::newRow("highest output") << 8.5 << false << 0 << 15U << true;
  QTest::newRow("below minimum") << 0.0 << false << 1 << 4U << false;
  QTest::newRow("below minimum, force") << 0.0 << true << 0 << 0U << true;
  // Up to the nominal maximum of 9 V, which is one step above the top tap
  QTest::newRow("above top tap") << 9.0 << false << 2 << 4U << false;
  QTest::newRow("above top tap, force") << 9.0 << true << 0 << 15U << true;
  QTest::newRow("above maximum") << 20.0 << false << 2 << 4U << false;
  QTest::newRow("above maximum, force") << 20.0 << true << 0 << 15U << true;
}

// Without 'force', an output out of range is refused and changes nothing.
// With it, the DAC goes to the nearest tap, which counts as success.
void TestEmulator::dacSetOut() {
  QFETCH(double const, out);
  QFETCH(bool const, force);
  QFETCH(int const, result);
  QFETCH(unsigned int const, tap);
  QFETCH(bool const, isSet);

  // 16 taps of 0.5 V from 1 V, at tap 4
  constexpr double untouched = -100;
  DAC dac(4, 4, 1, 9);
  double mismatch = untouched;
  QCOMPARE(dac.set_out(out, &mismatch, force), result);
  QCOMPARE(dac.tap(), tap);
  QCOMPARE(dac.out(), 1 + 0.5 * tap);
  QCOMPARE(mismatch, isSet ? dac.out() - out : untouched);

  // The mismatch is optional
  DAC other(4, 4, 1, 9);
  QCOMPARE(other.set_out(out, nullptr, force), result);
  QCOMPARE(other.tap(), tap);
}

// A calibration is copied only to an emulator with as many slices
void TestEmulator::calibrateChecksSliceCount() {
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(2), 0);
  double const nominal = emuhw.sliceSet[1].ana.getAtom(0, 0)->node.real_dac_gain_corr;

  EmulatorHw cal;
  QCOMPARE(cal.init(1), 0);
  QCOMPARE(emuhw.calibrate(cal), 1);

  QCOMPARE(cal.init(2), 0);
  Atom corrected = *cal.sliceSet[1].ana.getAtom(0, 0);
  corrected.node.real_dac_gain_corr = nominal + 0.25;
  // getAtom() is the only access to an atom outside the editors
  const_cast<Atom*>(cal.sliceSet[1].ana.getAtom(0, 0))->calibrate(corrected); // NOLINT(cppcoreguidelines-pro-type-const-cast)
  QCOMPARE(emuhw.calibrate(cal), 0);
  QCOMPARE(emuhw.sliceSet[1].ana.getAtom(0, 0)->node.real_dac_gain_corr, nominal + 0.25);
}

// The DAC gain words hold the DAC corrections, and not those of the ADC
void TestEmulator::dacGainUsesDacCalibration() {
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(1), 0);
  Slice const& slice = emuhw.sliceSet[0];
  // Atoms are calibrated from a slice with the corrections
  Atom calibrated = *slice.ana.getAtom(0, 0);
  calibrated.node.real_dac_gain_corr = 1.25;
  calibrated.node.imag_dac_gain_corr = 1.5;
  calibrated.node.real_adc_gain_corr = 0.75;
  calibrated.node.imag_adc_gain_corr = 0.5;
  // getAtom() is the only access to an atom outside the editors
  const_cast<Atom*>(slice.ana.getAtom(0, 0))->calibrate(calibrated); // NOLINT(cppcoreguidelines-pro-type-const-cast)

  // [Q2.10 imag] [Q2.10 real]
  constexpr uint32_t expected = (1536U << 12) | 1280U;
  std::vector<uint32_t> tdGain;
  encoder::detail::encode_TDDACGain(slice, tdGain);
  QVERIFY(!tdGain.empty());
  QCOMPARE(tdGain[0], expected);

  std::vector<uint32_t> adcGain, adcOffset, gpfGain, dacOffset;
  encoder::detail::encode_GPFADCDACgot(slice, adcGain, adcOffset, gpfGain, dacOffset);
  QVERIFY(!gpfGain.empty());
  QCOMPARE(gpfGain[0], expected);
}

// The tap for a resistance gives that resistance back, to within a tap step
void TestEmulator::potentiometerTapFromResistance() {
  constexpr double rab = POTENTIOMETER_RAB, rw = POTENTIOMETER_RW;
  constexpr int taps = 1 << POTENTIOMETER_RESOLUTION;
  for (bool const swA : {true, false}) {
    for (int ohm = 200; ohm < 9900; ohm += 100) {
      double const r = ohm;
      int const tap = Potentiometer::tap_from_r(r, rab, rw, swA);
      QVERIFY(tap >= 0 && tap <= taps);
      double const n = static_cast<double>(tap) / taps;
      double const upper = (1 - n) * rab;
      double const back = swA ? n * rab + upper * rw / (upper + rw) : n * rab + rw;
      QVERIFY2(std::abs(back - r) < rab / taps, qPrintable(QString::number(r)));
    }
  }
}

void TestEmulator::mapperHintsSkipFloatingLink_data() {
  QTest::addColumn<int>("from");
  QTest::addColumn<int>("to");
  QTest::newRow("from bus mapped") << 1 << 2;
  QTest::newRow("to bus mapped") << 2 << 1;
}

// The diagonal link to the next slice of the last-column atom in the second
// row from the top is not connected. It is not offered to a branch from
// either of its ends, whether the bus there is the from or the to bus.
void TestEmulator::mapperHintsSkipFloatingLink() {
  QFETCH(int const, from);
  QFETCH(int const, to);
  Powersystem pws = oneBranchSystem(from, to);
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(2), 0);
  size_t rows = 0, cols = 0;
  emuhw.sliceSet[0].ana.size(rows, cols);
  int const top = 2 * static_cast<int>(rows) - 2;
  int const last = 2 * static_cast<int>(cols) - 2;

  // Hint for the link between 'row' and the row above it on the next slice,
  // with bus 1 at one of its ends
  auto hintAt = [&](int row, bool lowerEnd) {
    PwsMapperModel mmd(&pws, &emuhw);
    if (mmd.init() != 0) return -1;
    place(mmd, PWSMODELELEMENTTYPE_BUS, 1, lowerEnd ? 0 : 2,
          lowerEnd ? row : row + 2, last);
    mmd.hintComponent(PWSMODELELEMENTTYPE_BR, 0);
    return mmd.hints().at(1).at(static_cast<size_t>(row) + 1)
        .at(static_cast<size_t>(last));
  };
  for (bool const lowerEnd : {true, false}) {
    QCOMPARE(hintAt(top - 2, lowerEnd), static_cast<int>(MAPHINT_INACTIVE));
    // The same link one row lower exists
    QCOMPARE(hintAt(top - 4, lowerEnd), static_cast<int>(MAPHINT_ACTIVEVALID));
  }
}

// A mapping (from a file, say) that uses the floating link is rejected
void TestEmulator::mappingOnFloatingLinkIsInvalid() {
  Powersystem const pws = oneBranchSystem(1, 2);
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(2), 0);
  size_t rows = 0, cols = 0;
  emuhw.sliceSet[0].ana.size(rows, cols);
  int const top = 2 * static_cast<int>(rows) - 2;
  int const last = 2 * static_cast<int>(cols) - 2;
  PwsMapperModel mmd(&pws, &emuhw);
  QCOMPARE(mmd.init(), 0);
  auto validateAt = [&](int row) {
    place(mmd, PWSMODELELEMENTTYPE_BUS, 1, 0, row, last);
    place(mmd, PWSMODELELEMENTTYPE_BUS, 2, 2, row + 2, last);
    place(mmd, PWSMODELELEMENTTYPE_BR, 1, 1, row + 1, last);
    return mmd.validate();
  };
  QCOMPARE(validateAt(top - 4), 0);
  QVERIFY(validateAt(top - 2) != 0);
}

// Removing an element that the model does not have changes nothing
void TestEmulator::removeElementMissingFromModel() {
  Powersystem const pws = threeBusSystem();
  EmulatorHw emuhw;
  QCOMPARE(emuhw.init(1), 0);
  PwsMapperModel mmd(&pws, &emuhw);
  QCOMPARE(mmd.init(), 0);
  size_t const buses = mmd.busElements_size();
  size_t const branches = mmd.branchElements_size();
  size_t const gens = mmd.genElements_size();
  size_t const loads = mmd.loadElements_size();
  for (int const type : {PWSMODELELEMENTTYPE_BUS, PWSMODELELEMENTTYPE_BR,
                   PWSMODELELEMENTTYPE_GEN, PWSMODELELEMENTTYPE_LOAD})
    QVERIFY(mmd.remElement(type, 9999) != 0);
  QCOMPARE(mmd.busElements_size(), buses);
  QCOMPARE(mmd.branchElements_size(), branches);
  QCOMPARE(mmd.genElements_size(), gens);
  QCOMPARE(mmd.loadElements_size(), loads);

  QCOMPARE(mmd.remElement(PWSMODELELEMENTTYPE_BUS, 1), 0);
  QCOMPARE(mmd.busElements_size(), buses - 1);
  QCOMPARE(mmd.getElement_mdlId(PWSMODELELEMENTTYPE_BUS, 1), -1);
}

void TestEmulator::fittingOfExamplesIsValid_data() {
  QTest::addColumn<QString>("example");
  QTest::newRow("5-bus") << "5-bus";
  QTest::newRow("9-bus") << "9-bus";
  // Has branches so short that they are fitted as short circuits
  QTest::newRow("18-bus") << "18-bus";
}

void TestEmulator::fittingOfExamplesIsValid() {
  QFETCH(QString const, example);
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample(example, pws, scs));
  Emulator emu(&pws);
  QVERIFY(mapOnFourSlices(emu));
  for (EmulatorOpType const op : {EMU_OPTYPE_GPF, EMU_OPTYPE_DCPF, EMU_OPTYPE_TD}) {
    emu.defaultRatios(op);
    QCOMPARE(emu.autoFitting(op), 0);
    for (std::string const& error : emu.fittingErrors(op)) qWarning("%s", error.c_str());
    QCOMPARE(emu.validateFitting(op), 0);
    QCOMPARE(emu.state(), static_cast<int>(EMU_STATE_FITOK));
  }
}

// A system that is mapped but was never fitted
void TestEmulator::fittingRejectsUnfittedSystem() {
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample("9-bus", pws, scs));
  Emulator emu(&pws);
  QVERIFY(mapOnFourSlices(emu));
  QCOMPARE(emu.fittingErrors(EMU_OPTYPE_GPF).size(),
           pws.getBranchCount() + pws.getBusCount());
  QCOMPARE(emu.fittingErrors(EMU_OPTYPE_DCPF).size(),
           pws.getBranchCount() + pws.getBusCount());
  QCOMPARE(emu.fittingErrors(EMU_OPTYPE_TD).size(),
           pws.getBranchCount() + pws.getGenCount() + pws.getLoadCount());
  QVERIFY(emu.validateFitting(EMU_OPTYPE_TD) != 0);
  QCOMPARE(emu.state(), static_cast<int>(EMU_STATE_MAPOK));
}

// A branch that needs more than the potentiometers' maximum resistance; once
// it is out of service it needs nothing
void TestEmulator::fittingRejectsBranchOutOfRange() {
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample("9-bus", pws, scs));
  Emulator emu(&pws);
  QVERIFY(mapOnFourSlices(emu));
  emu.defaultRatios(EMU_OPTYPE_GPF);
  Branch* br = pws.getBranch(size_t(0));
  br->X = 10;
  QCOMPARE(emu.autoFitting(EMU_OPTYPE_GPF), 0);
  std::vector<std::string> const errors = emu.fittingErrors(EMU_OPTYPE_GPF);
  QCOMPARE(errors.size(), size_t(1));
  QVERIFY(QString::fromStdString(errors[0])
              .startsWith(QString("Branch with ext id %1 ").arg(br->extId)));
  QVERIFY(emu.validateFitting(EMU_OPTYPE_GPF) != 0);

  br->status = false;
  QCOMPARE(emu.autoFitting(EMU_OPTYPE_GPF), 0);
  QCOMPARE(emu.validateFitting(EMU_OPTYPE_GPF), 0);
}

// With the largest impedance ratio its branches allow, the 9-bus system has a
// generator whose reactance is out of range. An automatic run stops there
// rather than using the resistance that was set before.
void TestEmulator::fittingRejectsGeneratorOutOfRange() {
  Powersystem pws("", 100, 50);
  ScenarioSet scs;
  QVERIFY(loadExample("9-bus", pws, scs));
  Emulator emu(&pws);
  QVERIFY(mapOnFourSlices(emu));
  emu.defaultRatios(EMU_OPTYPE_TD);
  emu.autoRatioZ(EMU_OPTYPE_TD);
  QCOMPARE(emu.preconditionEmulator(EMU_OPTYPE_TD), 15);
  QCOMPARE(emu.state(), static_cast<int>(EMU_STATE_MAPOK));
  std::vector<std::string> const errors = emu.fittingErrors(EMU_OPTYPE_TD);
  QCOMPARE(errors.size(), size_t(1));
  QVERIFY(QString::fromStdString(errors[0]).startsWith("Generator with ext id 3 "));

  emu.defaultRatios(EMU_OPTYPE_TD);
  QCOMPARE(emu.preconditionEmulator(EMU_OPTYPE_TD), 0);
}

QTEST_GUILESS_MAIN(TestEmulator)
#include "tst_emulator.moc"
