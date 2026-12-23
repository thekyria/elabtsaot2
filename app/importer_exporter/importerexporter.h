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
int importProject(const std::string& filename,
                  std::string& pwsfilename,
                  std::string& schfilename,
                  std::string& mapfilename,
                  std::string& scsfilename);
int importPowersystem(const std::string& filename, Powersystem* pws);
int logPowerSystem(Powersystem const& pws, std::ostream& ostr);
int logPowerSystem(Powersystem const& pws, std::string const& filename);
int importSchematic(const std::string& filename, PwsSchematicModel* smd);
int importMapping(const std::string& filename,
                  PwsMapperModel* mmd,
                  EmulatorHw const* emuhw = nullptr,
                  Powersystem const* pws = nullptr);
int importEncoding(const std::string& filename, size_t sliceId, Emulator& emu, bool force);
int importScenarioSet(const std::string& filename, ScenarioSet* scs);
int importTDResults(const std::string& filename, TDResults* res);
int importCalibrationValues(const std::string& filename_, CalibrationEditor* cal);
int exportPowersystem(const std::string& filename, Powersystem const* pws);
int exportSchematic(const std::string& filename, PwsSchematicModel const* smd);
int exportMapping(const std::string& filename, PwsMapperModel const* mmd);
int exportScenarioSet(const std::string& filename, ScenarioSet const* scs);
int exportTDResults(const std::string& filename, TDResults const* res); //!< Exports a set of TDResults
int exportCalibrationValues(const std::string& filename_, CalibrationEditor* cal);

int validateSchema(const std::string& xsdPath, const std::string& xmlPath);


} // end of namespace io
} // end of namespace elabtsaot

#endif // IMPORTEREXPORTER_H
