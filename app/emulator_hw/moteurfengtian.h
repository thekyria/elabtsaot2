
#ifndef MOTEURFENGTIAN_H
#define MOTEURFENGTIAN_H

#include "ssengine.h"
#include "powersystem.h"
#include <boost/numeric/ublas/vector.hpp>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace elabtsaot{

class Emulator;

class MoteurFengtian : public SSEngine {

 public:

  MoteurFengtian(Emulator* emu, Logger* log = nullptr);
  ~MoteurFengtian() override = default;

  int resetGPF() const;

private:

  int do_solvePowerFlow(Powersystem const& pws, ublas::vector<complex>& V) const override;
  void _getOptions(int& method,
                   bool& flatStart, double& beta1, double& beta2,
                   double& Ptolerance, double& Qtolerance,
                   size_t& maxIterCount, int& trigDelay) const;

  int _gpf(Powersystem const& pws, ublas::vector<complex>& V, bool& converged,
           double beta1, double beta2, double Ptolerance, double Qtolerance, size_t maxIterCount, int trigDelay) const;
  int _waitForGPFConvergence(double timeout_, bool& converged) const;
  void _parseVoltage(std::vector<uint32_t> const& val, std::vector<complex>& out) const;
  int _dcpf(Powersystem const& pws, ublas::vector<complex> const& V, bool& converged) const;

  Emulator* _emu;

};

} // end of namespace elabtsaot

#endif // MOTEURFENGTIAN_H
