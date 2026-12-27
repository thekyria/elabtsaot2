/*!
\filename importerexporter.h
\brief Definition filename for class ImporterExporter

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Fragkiskos Koufogiannis, fkoufis at gmail dot com
\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
\author Lilis Georgios, georgios.lilis at epfl dot ch, Elab
EPFL
*/

#ifndef IMPORTEREXPORTER_H
#define IMPORTEREXPORTER_H

#include <string>
#include <cstddef>
#include <ostream>

namespace elabtsaot{

class Powersystem;
class PwsSchematicModel;
class PwsMapperModel;
class EmulatorHw;
class Emulator;
class ScenarioSet;
class TDResults;
class CalibrationEditor;

namespace io{

// Note: In the following, 'filename' param should be passed with its extension
int importProject(std::string const& filename,
                  std::string& pwsfilename,
                  std::string& schfilename,
                  std::string& mapfilename,
                  std::string& scsfilename);
int importPowersystem(std::string const& filename, Powersystem* pws);
int logPowerSystem(Powersystem const& pws, std::ostream& ostr);
int logPowerSystem(Powersystem const& pws, std::string const& filename);
int importSchematic(std::string const& filename, PwsSchematicModel* smd);
int importMapping(std::string const& filename,
                  PwsMapperModel* mmd,
                  EmulatorHw const* emuhw = nullptr,
                  Powersystem const* pws = nullptr);
int importEncoding(std::string const& filename, size_t sliceId, Emulator& emu, bool force);
int importScenarioSet(std::string const& filename, ScenarioSet* scs);
int importTDResults(std::string const& filename, TDResults* res);
int importCalibrationValues(std::string const& filename_, CalibrationEditor* cal);
int exportPowersystem(std::string const& filename, Powersystem const* pws);
int exportSchematic(std::string const& filename, PwsSchematicModel const* smd);
int exportMapping(std::string const& filename, PwsMapperModel const* mmd);
int exportScenarioSet(std::string const& filename, ScenarioSet const* scs);
int exportTDResults(std::string const& filename, TDResults const* res); //!< Exports a set of TDResults
int exportCalibrationValues(std::string const& filename_, CalibrationEditor const* cal);

int validateSchema(std::string const& xsdPath, std::string const& xmlPath);


} // end of namespace io
} // end of namespace elabtsaot

#endif // IMPORTEREXPORTER_H
