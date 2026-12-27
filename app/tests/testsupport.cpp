#include "testsupport.h"

#include "branch.h"
#include "bus.h"
#include "generator.h"
#include "importerexporter.h"
#include "moteurlapack.h"
#include "powersystem.h"
#include "scenarioset.h"

#include <QtTest> // IWYU pragma: keep
#include <QObject>

#include <string>

namespace elabtsaot::testsupport {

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

std::string exampleProject(QString const& name) {
  return QStringLiteral(ELABTSAOT2_EXAMPLES_DIR "/%1/%1.etp").arg(name)
      .toStdString();
}

bool loadExample(QString const& name, Powersystem& pws, ScenarioSet& scs,
                 bool solve) {
  std::string pwsFile, schFile, mapFile, scsFile;
  return io::importProject(exampleProject(name), pwsFile, schFile, mapFile,
                           scsFile) == 0
      && io::importPowersystem(pwsFile, &pws) == 0 && pws.validate() == 0
      && (!solve || MoteurLapack().solvePowerFlow(pws) == 0)
      && io::importScenarioSet(scsFile, &scs) == 0;
}

}  // namespace elabtsaot::testsupport
