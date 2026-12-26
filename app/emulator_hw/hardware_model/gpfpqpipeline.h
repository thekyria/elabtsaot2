/*!
\file gpfpqpipeline.h
\brief Definition file for class GPFPQPipeline

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef GPFPQPIPELINE_H
#define GPFPQPIPELINE_H

#include <complex>
#include <cstddef>
#include <vector>

#include "pipeline.h" // includes <string>, <vector>, <utility>

namespace elabtsaot{

class Bus;

class GPFPQPipeline : public Pipeline {

 public:

  GPFPQPipeline(size_t element_capacity, size_t ver_dim, size_t hor_dim);
  ~GPFPQPipeline() override = default;
  void reset() override;

  int insert_element(size_t ver_pos, size_t hor_pos, Bus const& el, bool overwrite);
  int remove_element(size_t ver_pos, size_t hor_pos);

  std::vector<std::complex<double> > Sset; //!< P & Q setpoints [pu]
  std::vector<std::complex<double> > I0; //!< Initial current flow [p.u.]

};

} // end of namespace elabtsaot

#endif // GPFPQPIPELINE_H
