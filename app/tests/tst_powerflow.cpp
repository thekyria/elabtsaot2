// Power flow: the engines on small systems built in code, and editing a power
// system.

#include "testsupport.h"

#include "branch.h"
#include "bus.h"
#include "generator.h"
#include "load.h"
#include "moteurlapack.h"
#include "moteurrenard.h"
#include "powersystem.h"
#include "property.h"
#include "ssengine.h"
#include "ssutils.h"

#include <QtTest> // IWYU pragma: keep
#include <QObject>

#include <cmath>
#include <complex>
#include <cstddef>
#include <memory>
#include <vector>

using namespace elabtsaot;
using namespace elabtsaot::testsupport;

using cplx = std::complex<double>;

namespace {

// Load types survive a round trip; checked at compile time
consteval unsigned int typeAfterSetting(unsigned int type) {
  Load load;
  load.setType(type);
  return load.type();
}
static_assert(Load().type() == LOADTYPE_CONSTP);
static_assert(typeAfterSetting(LOADTYPE_CONSTI) == LOADTYPE_CONSTI);
static_assert(typeAfterSetting(LOADTYPE_CONSTZ) == LOADTYPE_CONSTZ);

std::unique_ptr<SSEngine> makeEngine(QString const& name) {
  if (name == "renard") return std::unique_ptr<SSEngine>(new MoteurRenard());
  return std::unique_ptr<SSEngine>(new MoteurLapack());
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

// MoteurLapack's property keys (an enum private to moteurlapack.cpp)
constexpr int kLapackFlatStart = 0;
constexpr int kLapackMethod = 3;
constexpr int kLapackMethodDc = 1;

}  // namespace

class TestPowerFlow : public QObject {
  Q_OBJECT

 private slots:
  void powerFlowTwoBus_data();
  void powerFlowTwoBus();
  void powerFlowPvBus_data();
  void powerFlowPvBus();
  void powerFlowEnginesAgree();
  void branchFlowsAddUpToBusPower();
  void branchFlowOfTransformerAndOfflineBranch();
  void deleteBusRecursive();
  void dcPowerFlowTwoSlacks();
  void powerFlowNeedsSlack();
};

void TestPowerFlow::powerFlowTwoBus_data() {
  QTest::addColumn<QString>("engine");
  QTest::newRow("renard") << "renard";
  QTest::newRow("lapack") << "lapack";
}

void TestPowerFlow::powerFlowTwoBus() {
  QFETCH(QString const, engine);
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
  cplx const V1 = std::polar(slack->V, slack->theta);
  cplx const V2 = std::polar(load->V, load->theta);
  cplx const I12 = (V1 - V2) / cplx(0.01, 0.1);
  cplx const S1 = V1 * std::conj(I12);
  cplx const S2 = V2 * std::conj(-I12);
  QVERIFY(std::abs(S2 - cplx(-0.5, -0.2)) < kTol);
  QVERIFY(std::abs(S1 - cplx(slack->P, slack->Q)) < kTol);
  // The slack bus covers the load plus the line losses R*|I|^2
  QVERIFY(std::abs(slack->P + load->P - 0.01 * std::norm(I12)) < kTol);

  // The load takes the solved bus power
  Load const* pLoad = pws.getLoad(size_t(0));
  QVERIFY(std::abs(pLoad->Pdemand - 0.5) < kTol);
  QVERIFY(std::abs(pLoad->Qdemand - 0.2) < kTol);
}

void TestPowerFlow::powerFlowPvBus_data() {
  powerFlowTwoBus_data();
}

void TestPowerFlow::powerFlowPvBus() {
  QFETCH(QString const, engine);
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
  double const losses = slack->P + pv->P + pq->P;
  QVERIFY(losses > 0 && losses < 0.1);
  // The generator takes the solved bus power
  QVERIFY(std::abs(pws.getGenerator(size_t(0))->Pgen - 0.4) < kTol);
}

// What enters the branches at a bus is what is injected into the bus
void TestPowerFlow::branchFlowsAddUpToBusPower() {
  Powersystem pws = threeBusSystem();
  QCOMPARE(pws.validate(), 0);
  QCOMPARE(MoteurLapack().solvePowerFlow(pws), 0);
  std::vector<cplx> S(pws.getBusCount());
  for (size_t k = 0; k != pws.getBranchCount(); ++k) {
    Branch const* br = pws.getBranch(k);
    int const f = pws.getBus_intId(br->fromBusExtId);
    int const t = pws.getBus_intId(br->toBusExtId);
    Bus const* from = pws.getBus(static_cast<size_t>(f));
    Bus const* to = pws.getBus(static_cast<size_t>(t));
    ssutils::BranchFlow const flow = ssutils::calculateBranchFlow(
        *br, std::polar(from->V, from->theta), std::polar(to->V, to->theta));
    S[static_cast<size_t>(f)] += flow.Sfrom;
    S[static_cast<size_t>(t)] += flow.Sto;
  }
  for (size_t k = 0; k != pws.getBusCount(); ++k) {
    Bus const* bus = pws.getBus(k);
    QVERIFY(std::abs(S[k] - cplx(bus->P, bus->Q)) < kTol);
  }
}

void TestPowerFlow::branchFlowOfTransformerAndOfflineBranch() {
  // An ideal ratio of 1.1 and a phase shift: no current when the from end
  // is at 1.1 times the voltage of the to end, and leads it by the shift
  Branch br = makeBranch(1, 1, 2, 0.01, 0.1, 0);
  br.Xratio = 1.1;
  br.Xshift = 0.2;
  constexpr cplx Vto(1, 0);
  ssutils::BranchFlow flow =
      ssutils::calculateBranchFlow(br, std::polar(1.1, 0.2), Vto);
  QVERIFY(std::abs(flow.Ifrom) < kTol);
  QVERIFY(std::abs(flow.Ito) < kTol);
  flow = ssutils::calculateBranchFlow(br, cplx(1.1, 0), Vto);
  QVERIFY(std::abs(flow.Ifrom) > 0.1);

  br.status = false;
  flow = ssutils::calculateBranchFlow(br, cplx(1.1, 0), Vto);
  QCOMPARE(std::abs(flow.Ifrom) + std::abs(flow.Ito), 0.0);
  QCOMPARE(std::abs(flow.Sfrom) + std::abs(flow.Sto), 0.0);
}

void TestPowerFlow::powerFlowEnginesAgree() {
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

// Deleting a bus with recursive set also deletes the branches and generators
// connected to it; bus 1's branches are the first ones in the set
void TestPowerFlow::deleteBusRecursive() {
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

// DC power flow with two slack buses at different angles: the PQ bus
// between two equal lines, with no injection, sits at their mean angle.
// Only the first slack used to count.
void TestPowerFlow::dcPowerFlowTwoSlacks() {
  Powersystem pws("two slacks", 100, 50);
  Bus const a = makeBus(1, BUSTYPE_SLACK, 0, 0, 1.0);
  Bus b = makeBus(3, BUSTYPE_SLACK, 0, 0, 1.0);
  b.theta = 0.1;
  pws.addBus(a);
  pws.addBus(makeBus(2, BUSTYPE_PQ, 0, 0, 1.0));
  pws.addBus(b);
  pws.addBranch(makeBranch(1, 1, 2, 0, 0.1, 0));
  pws.addBranch(makeBranch(2, 2, 3, 0, 0.1, 0));
  QCOMPARE(pws.validate(), 0);

  MoteurLapack engine;
  QCOMPARE(engine.updateProperty(elabtsaot::property(kLapackFlatStart, false)), 0);
  QCOMPARE(engine.updateProperty(elabtsaot::property(kLapackMethod, kLapackMethodDc)), 0);
  QCOMPARE(engine.solvePowerFlow(pws), 0);
  double const theta = pws.getBus(size_t(1))->theta;
  QVERIFY2(std::abs(theta - 0.05) < kTol,
           qPrintable(QString("PQ bus angle %1, expected 0.05").arg(theta)));
  QVERIFY(std::abs(pws.getBus(size_t(2))->theta - 0.1) < kTol);
}

// A system with no slack bus is refused, by both methods, rather than read
// out of bounds (DC) or left to a singular matrix (Newton-Raphson)
void TestPowerFlow::powerFlowNeedsSlack() {
  for (int const method : {0, kLapackMethodDc}) {
    Powersystem pws("no slack", 100, 50);
    pws.addBus(makeBus(1, BUSTYPE_PQ, 0.5, 0, 1.0));
    pws.addBus(makeBus(2, BUSTYPE_PQ, -0.5, 0, 1.0));
    pws.addBranch(makeBranch(1, 1, 2, 0.01, 0.1, 0));
    QCOMPARE(pws.validate(), 0);
    MoteurLapack engine;
    QCOMPARE(engine.updateProperty(elabtsaot::property(kLapackMethod, method)), 0);
    QCOMPARE(engine.solvePowerFlow(pws), 3);
  }
}

QTEST_GUILESS_MAIN(TestPowerFlow)
#include "tst_powerflow.moc"
