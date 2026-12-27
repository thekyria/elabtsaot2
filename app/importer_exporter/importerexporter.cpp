
#include "importerexporter.h"
using namespace elabtsaot;

#include "powersystemxmlhandler.h"
#include "schematicxmlhandler.h"
#include "mappingxmlhandler.h"
#include "scenariosetxmlhandler.h"
#include "calibrationxmlhandler.h"
#include "pwsschematicmodel.h"
#include "pwsmappermodel.h"
#include "powersystem.h"
#include "emulatorhw.h"
#include "emulator.h"
#include "scenarioset.h"
#include "ssutils.h"
#include "branch.h"
#include "bus.h"
#include "tdresults.h"
#include "auxiliary.h"
#include "calibrationeditor.h"
#include "pwsmodelelement.h"
#include "tdresultsidentifier.h"

#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QXmlStreamReader>
#include <QDir>
#include <QFileDevice>
#include <QFileInfo>
#include <QList>
#include <QVector>

#include <libxml/parser.h>
#include <libxml/xmlschemas.h>




#include <cmath>
#include <complex>
#include <cstddef>
#include <cstring>
#include <string>
using std::string;
#include <iostream>
using std::ostream;
using std::ios;
using std::cout;
using std::endl;
#include <limits>
using std::numeric_limits;
#include <fstream>
#include <cstdint>
#include <cstdio>
#include <libxml/tree.h>
#include <libxml/valid.h>
#include <libxml/xmlversion.h>
using std::ofstream;

using std::vector;

int io::importProject(string const& filename_,
                      string& pwsfilename,
                      string& schfilename,
                      string& mapfilename,
                      string& scsfilename){
  QString const filename(QString::fromStdString(filename_));
  QFile file( filename );
  if ( !file.open(QFile::ReadOnly | QFile::Text) ) // open() returns true if ok
    return 1;
  QTextStream fin(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
  fin.setCodec("UTF-8"); // Qt 6 reads UTF-8 by default
#endif

  QString temp;
  QString tempBuffer;
  // ----- start '$$' delimiter -----
  bool startDelimeterRead = false;
  while ( !startDelimeterRead ){
    temp = fin.readLine();
    if ( temp.isNull() )
      return 2; // EOF reach prematurely
    if ( temp.startsWith("$$") )
      startDelimeterRead = true;
  }

  // ----- title/description section -----
  string title;
  bool mainDelimeterRead = false;
  tempBuffer.clear();
  while ( !mainDelimeterRead ){
    temp = fin.readLine();
    if ( temp.isNull() )
      return 5; // EOF reach prematurely
    if ( temp.startsWith("$$") )
      mainDelimeterRead = true;
    else
      tempBuffer.append( temp );
  }
  title = tempBuffer.toStdString();

  // ----- main part -----
  QFileInfo const fileinfo(filename);
  QDir const dir( fileinfo.dir() );
  bool footerDelimeterRead = false;
  while ( !footerDelimeterRead ){
    temp = fin.readLine();
    temp = temp.simplified(); // change all whitespace to ASCII #32 (space)
    temp.replace( " ", "" );  // delete all whitespace
    if ( temp.isNull() ){
      return 7; // EOF reach prematurely
    } else if ( temp.startsWith("$$") ){
      footerDelimeterRead = true;
    } else {
      if ( temp.startsWith("pws") ){
        temp.remove(0,4);
        if ( temp.endsWith(".xml") )
          pwsfilename = dir.absoluteFilePath(temp).toStdString();
      } else if ( temp.startsWith("sch") ){
        temp.remove(0,4);
        if ( temp.endsWith(".xml") )
          schfilename = dir.absoluteFilePath(temp).toStdString();
      } else if ( temp.startsWith("map") ){
        temp.remove(0,4);
        if ( temp.endsWith(".xml") )
          mapfilename = dir.absoluteFilePath(temp).toStdString();
      } else if ( temp.startsWith("scs") ){
        temp.remove(0,4);
        if ( temp.endsWith(".xml") )
          scsfilename = dir.absoluteFilePath(temp).toStdString();
      }
    }
  }
  return 0;
}

int io::importPowersystem(string const& filename_, Powersystem* pws){
  QString const filename(QString::fromStdString(filename_));

  if ( pws == nullptr )
    return -1;

  // Check xml's consistency according to schema
  if( validateSchema( ":/xml_schemas/powersystem.xsd", filename_ ) ){
    cout << "The XML file is not built according to the powersystem schema."
         << endl;
    return 1;
  }

  QFile xmlFile( filename );
  Powersystem tempws("xml import power system", 100, 50);
  PowersystemXMLHandler handler( &tempws );
  if ( !handler.parse( &xmlFile ) ){
    cout << "Error parsing xml file: "
         << handler.errorString().toStdString() << endl;
    return 2;
  }

  if( int const ans = tempws.validate() ){
    cout << "Powersystem contained in the XML file cannot be validated" << endl;
    cout << "Exit code: " << ans << " Aborting ... " << endl;
    return 3;
  } else{
    // Powersystem properly validated - copy to the provided argument
    *pws = tempws;
  }

  return 0;
}

namespace {

// Writes the power [pu] and the current magnitude [pu] that enter a branch at
// each of its ends, for the voltages stored in the buses of pws
void logBranchFlow(Powersystem const& pws, Branch const& branch, ostream& ostr){
  Bus const* from = pws.getBus(static_cast<size_t>(pws.getBus_intId(branch.fromBusExtId)));
  Bus const* to = pws.getBus(static_cast<size_t>(pws.getBus_intId(branch.toBusExtId)));
  ssutils::BranchFlow const flow = ssutils::calculateBranchFlow(
      branch, std::polar(from->V, from->theta), std::polar(to->V, to->theta));
  for (double const val : { flow.Sfrom.real(), flow.Sfrom.imag(),
                      flow.Sto.real(), flow.Sto.imag(),
                      std::abs(flow.Ifrom), std::abs(flow.Ito) }){
    ostr.width(9);
    ostr << val;
  }
}

} // end of anonymous namespace

int io::logPowerSystem(Powersystem const& pws, ostream& ostr){

  if ( ostr.bad() )
    // Error writing to ostr!
    return 10;

  size_t k = 0;                               // counter

  ostr.precision(5);        // sets the decimal precision to be used by output
  // operations at 5 significant digits
  //ostr.width(xxx);        // set field width to xxx BUT works only for the
  // next insertion operation; no turn around.
  ostr.setf ( ios::fixed, ios::floatfield );  // use fixed-point notation

  ostr << "========================================" ;
  ostr << "=======================================" ;
  ostr << endl;
  ostr << "\tBus Data" << endl;
  ostr << "========================================" ;
  ostr << "=======================================" ;
  ostr << endl;
  ostr << endl;

  ostr.width(5);
  ostr << "Id";
  ostr.width(9);
  ostr << "V";
  ostr.width(9);
  ostr << "theta";
  ostr.width(9);
  ostr << "P";
  ostr.width(9);
  ostr << "Q" << endl;
  for (k=0; k!=pws.getBusCount(); ++k){
    Bus const* bus = pws.getBus(k);
    ostr.width(5);
    ostr << bus->extId;          // bus ext id
    ostr.width(9);
    ostr << bus->V;            // bus voltage magnitude
    ostr.width(9);
    ostr << bus->theta;           // bus voltage angle
    ostr.width(9);
    ostr << bus->P;            // P at bus
    ostr.width(9);
    ostr << bus->Q;            // Q at bus
    ostr << endl;
  }
  ostr << endl;

  ostr << "========================================" ;
  ostr << "=======================================" ;
  ostr << endl;
  ostr << "\tBranch Data (* denotes online)" << endl;
  ostr << "========================================" ;
  ostr << "=======================================" ;
  ostr << endl;
  ostr << endl;

  ostr.width(5);
  ostr << "Id";
  ostr.width(5);
  ostr << "from";
  ostr.width(5);
  ostr << "to";
  ostr.width(9);
  ostr << "P_f";
  ostr.width(9);
  ostr << "Q_f";
  ostr.width(9);
  ostr << "P_t";
  ostr.width(9);
  ostr << "Q_t";
  ostr.width(9);
  ostr << "I_f";
  ostr.width(9);
  ostr << "I_t";
  ostr << endl;
  for (k=0; k!=pws.getBranchCount(); ++k){
    Branch const* branch = pws.getBranch(k);
    if ( branch->status )
      ostr << "*";
    else
      ostr << " ";
    ostr.width(4);
    ostr << branch->extId;        // branch ext id
    ostr.width(5);
    ostr << branch->fromBusExtId; // branch from bus ext id
    ostr.width(5);
    ostr << branch->toBusExtId;   // branch to bus ext id
    logBranchFlow(pws, *branch, ostr);
    ostr << endl;
  }
  ostr << endl;

  ostr << "========================================" ;
  ostr << "=======================================" ;
  ostr << endl;
  ostr << "\tGenerator Data (* denotes online)" << endl;
  ostr << "========================================" ;
  ostr << "=======================================" ;
  ostr << endl;
  ostr << endl;

  ostr.width(5);
  ostr << "Id";
  ostr.width(9);
  ostr << "P";
  ostr.width(9);
  ostr << "Q";
  ostr.width(9);
  ostr << "E";
  ostr.width(9);
  ostr << "delta";
  ostr << endl;
  for (k=0; k!=pws.getGenCount(); ++k){
    Generator const* gen = pws.getGenerator(k);
    if (gen->status)
      ostr << "*";
    else
      ostr << " ";
    ostr.width(4);
    ostr << gen->extId;
    ostr.width(9);
    ostr << gen->Pgen;
    ostr.width(9);
    ostr << gen->Qgen;
    ostr.width(9);
    ostr << gen->Ess();
    ostr.width(9);
    ostr << gen->deltass();
    ostr << endl;
  }
  ostr << endl;

  return 0;
}

int io::logPowerSystem(Powersystem const& pws, string const& filename){

  int ans(0);
  ofstream ofstr;
  ofstr.open(filename.c_str(), std::ios::trunc);
  if (ofstr.is_open()){
    ans = logPowerSystem(pws,ofstr);
    ofstr.close();
  } else {
    // Error opening the file
    return 2;
  }
  return ans;
}

int io::importSchematic( string const& filename_, PwsSchematicModel* smd ){
  QString const filename(QString::fromStdString(filename_));

  if ( smd == nullptr )
    return -1;

  // Check xml's consistency according to schema
  if( validateSchema( ":/xml_schemas/schematic.xsd", filename_ ) ){
    cout << "The XML file is not built according to the schematic schema."
         << endl;
    return 1;
  }

  QFile xmlFile( filename );
  PwsSchematicModel temp_smd;
  SchematicXMLHandler handler( &temp_smd );
  if ( !handler.parse( &xmlFile ) ){
    cout << "Error parsing xml file: "
         << handler.errorString().toStdString() << endl;
    return 2;
  }

  return smd->copy( temp_smd );
}

int io::importMapping( string const& filename_,
                       PwsMapperModel* mmd,
                       EmulatorHw const* emuhw,
                       Powersystem const* pws){
  QString const filename(QString::fromStdString(filename_));

  if ( mmd == nullptr )
    return -1;

  // Check xml's consistency according to schema
  if( validateSchema( ":/xml_schemas/mapping.xsd", filename_ ) ){
    cout << "The XML file is not built according to the mapping schema."
         << endl;
    return 1;
  }

  QFile xmlFile( filename );
  PwsMapperModel temp_mmd( pws, emuhw );
  MappingXMLHandler handler( &temp_mmd );
  if ( !handler.parse( &xmlFile ) ){
    cout << "Error parsing xml file: "
         << handler.errorString().toStdString() << endl;
    return 2;
  }

  // Validate the imported mapping model against the emulator and the
  // powersystem provided as arguments
  int const ans = temp_mmd.validate();
  if( ans ){
    cout << "Mapping contained in the XML file cannot be validated" << endl;
    cout << "Exit code: " << ans << " Aborting ... " << endl;
    return 3;
  }

  return mmd->copy( temp_mmd );
}

int io::importEncoding(string const& filename_, size_t sliceId, Emulator& emu, bool force){
  QString const filename(QString::fromStdString(filename_));
  QFile file( filename );
  if (!file.open(QFile::ReadOnly | QFile::Text)) // open() returns true if ok
    return 1;
  QTextStream fin(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
  fin.setCodec("UTF-8"); // Qt 6 reads UTF-8 by default
#endif

  QString temp;
  vector<uint32_t> tempEncoding;
  temp = fin.readLine();
  while (!temp.isNull()){
    bool ok(true);
    uint32_t const tempUint = temp.toUInt(&ok,16);
    if (!ok){
      file.close();
      return 2;
    }
    tempEncoding.push_back(tempUint);
    temp = fin.readLine();
  }
  file.close(); // Close file

  // If force set, then emu.encoding is resized to accommodate the imported bitstream
  if (force)
    if (emu.encoding.size()<=sliceId)
      emu.encoding.resize(sliceId+1);

  if (tempEncoding.size()>0)
    emu.encoding.at(sliceId) = tempEncoding;

  return 0;
}

int io::importScenarioSet(string const& filename_, ScenarioSet* scs){
  QString const filename(QString::fromStdString(filename_));

  if (scs==nullptr) return -1;

  // Check xml's consistency according to schema
  if( validateSchema( ":/xml_schemas/scenariosset.xsd", filename_ ) ){
    cout << "The XML file is not built according to the scenario set schema."
         << endl;
    return 1;
  }

  QFile xmlFile( filename );
  ScenarioSet temp_scs;
  ScenarioSetXMLHandler handler( &temp_scs );
  if ( !handler.parse( &xmlFile ) ){
    cout << "Error parsing xml file: "
         << handler.errorString().toStdString() << endl;
    return 2;
  }

  *scs = temp_scs;
  return 0;
}

int io::importTDResults( string const& filename_, TDResults* res ){
  QString const filename(QString::fromStdString(filename_));

  if ( res == nullptr )
    return -1;

  QFile file( filename );
  if ( !file.open(QFile::ReadOnly | QFile::Text) ) // open() returns true if ok
    return 1;
  QTextStream fin(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
  fin.setCodec("UTF-8"); // Qt 6 reads UTF-8 by default
#endif

  QString temp;
  QString tempBuffer;
  // Fields in the format and data sections are separated by '$'
  QRegularExpression const fieldSeparator(R"(\s*\$\s*)");
  // Temp variables that correspond to a TDResults structure
  string sha1Digest;
  string title;
  string description;
  vector<bool> dataExists;
  vector<TDResultIdentifier> identifiers;
  vector<string> names;
  vector<string> units;
  vector<vector<double> > data;
  string footer;

  // ----- File beginning -----
  //  bool sha1DigestDelimeterRead = false;
  temp = fin.readLine();
  if ( !temp.startsWith("$$") )
    return 2;
  //  sha1DigestDelimeterRead = true;

  // ----- sha1digest section -----
  bool titleDelimeterRead = false;
  // In the form the digest has in memory, ending with a new line, which
  // exportTDResults relies on to end its line
  temp = fin.readLine();
  if ( !temp.contains("$$") ){
    sha1Digest = temp.toStdString() + '\n';
  } else {
    if ( temp.startsWith("$$") ){
      sha1Digest = "UNKNOWN\n";
      titleDelimeterRead = true;
    } else {
      // Weird sha1Digest read!
      return 3;
    }
  }
  if ( !titleDelimeterRead ){
    temp = fin.readLine();
    if ( !temp.contains("$$") )
      return 4;
  }

  // ----- title section -----
  bool descDelimeterRead = false;
  tempBuffer.clear();
  while ( !descDelimeterRead ){
    temp = fin.readLine();
    if ( temp.isNull() )
      return 5; // EOF reach prematurely
    if ( temp.startsWith("$$") )
      descDelimeterRead = true;
    else
      tempBuffer.append( temp );
  }
  title = tempBuffer.toStdString();

  // ----- desc section -----
  bool formatDelimeterRead = false;
  tempBuffer.clear();
  while ( !formatDelimeterRead ){
    temp = fin.readLine();
    if ( temp.isNull() )
      return 6; // EOF reach prematurely
    if ( temp.startsWith("$$") )
      formatDelimeterRead = true;
    else
      tempBuffer.append( temp );
  }
  description = tempBuffer.toStdString();

  // ----- format section -----
  bool dataDelimeterRead = false;
  while ( !dataDelimeterRead ){
    temp = fin.readLine();
    if ( temp.isNull() ){
      return 7; // EOF reach prematurely
    } else if ( temp.startsWith("$$") ){
      dataDelimeterRead = true;
    } else {
      // Parse format section proper
      QStringList const list = temp.split( fieldSeparator );
      if ( list.size() < 7 )
        return 8; // inconsistent format-line format
      dataExists.push_back( true );
      names.push_back( list.at(0).toStdString() );
      units.push_back( list.at(1).toStdString() );
      TDResultIdentifier tempTdri{};
      bool ok = true;
      tempTdri.elementType = list.at(2).toInt(&ok);
      if ( !ok ) return 81;
      tempTdri.variable = list.at(3).toInt(&ok);
      if ( !ok ) return 82;
      tempTdri.extId = list.at(4).toInt(&ok);
      if ( !ok ) return 83;
      identifiers.push_back( tempTdri );
    }
  }
  int const numberOfVariables = static_cast<int>(dataExists.size());
  data.resize( numberOfVariables );

  // ----- data section -----
  bool footerDelimeterRead = false;
  while ( !footerDelimeterRead ){
    temp = fin.readLine();
    if ( temp.isNull() ){
      return 9; // EOF reached prematurely
    } else if ( temp.startsWith("$$") ){
      footerDelimeterRead = true;
    } else {
      // Parse data section proper
      QStringList list = temp.split( fieldSeparator );
      if ( list.size() < numberOfVariables )
        return 10; // malformed data format line
      bool ok = true;
      for ( int k = 0 ; k != numberOfVariables ; ++k ){
        data[k].push_back( list[k].toDouble(&ok) );
        if ( !ok ) return 11; // malformed data format line
      }
    }
  }

  // ----- footer section -----
  temp = fin.readLine();
  while ( !temp.isNull() ){
    footer.append( temp.toStdString() );
    temp = fin.readLine();
  }

  // Close file
  file.close();

  // Write temp variables read from the file into the TDResults structure
  TDResults const tempRes( sha1Digest, title, description, dataExists, identifiers,
                     names, units, data, footer );
  *res = tempRes;

  return 0;
}

int io::importCalibrationValues(string const& filename_, CalibrationEditor* cal){

  QString const filename(QString::fromStdString(filename_));
  cout << "Importing from filename: " << filename.toStdString() << endl;

  // Check xml's consistency according to schema
  if (validateSchema( ":/xml_schemas/calibration.xsd", filename_ )){
    cout << "The XML file is not built according to the calibration schema." << endl;
    return 1;
  }

  QFile xmlfile( filename );
  if (!xmlfile.exists()){
    cout << "File not found!" << endl;
    return 2;
  }

  // Cal is the object pointer of calibrator in the mainwindow
  // We need the calibration editor object to writeback the xml
  if (cal==nullptr) return 3;
  cal->hardReset();
  CalibrationXMLHandler calibrationImporter(&xmlfile, cal);
  int ans = calibrationImporter.importfile();
  if (ans) {
    cout << "Failed to open xml file! error code: " << ans << endl;
    return 4;
  }

  ans = calibrationImporter.importXML();
  if (ans) {
    cout << "Failed to import xml file! error code: " << ans << endl;
    return 5;
  }

  return 0;
}

int io::exportPowersystem( string const& filename, Powersystem const* pws){

  FILE *f = fopen( filename.c_str(), "w" );
  if ( f == nullptr ) return 1;

  fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n");
  fprintf(f, "<powersystem xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n");

  // --------------- Output network's info ---------------
  fprintf(f, "<info>\n");
  fprintf(f, "\t<name> %s </name>\n", pws->name.c_str());
  fprintf(f, "\t<baseMVA> %.12f </baseMVA>\n", pws->baseS);
  fprintf(f, "\t<baseFreq> %.12f </baseFreq>\n", pws->baseF);
  fprintf(f, "</info>\n");
  fflush(f);

  // --------------- Output buses ---------------
  fprintf(f, "<buses>\n");
  for( size_t k = 0 ; k != pws->getBusCount(); ++k ){
    // Get bus at pos (intId) k
    Bus const* bus = pws->getBus(k);
    // Write its parameters to the xml file
    fprintf(f, "\t<bus>\n");
    fprintf(f, "\t\t<extId> %u </extId>\n", bus->extId);
    fprintf(f, "\t\t<name> %s </name>\n", bus->name.c_str());
    fprintf(f, "\t\t<type> %d </type>\n", bus->type);
    fprintf(f, "\t\t<Gsh> %.12f </Gsh>\n", bus->Gsh);
    fprintf(f, "\t\t<Bsh> %.12f </Bsh>\n", bus->Bsh);
    fprintf(f, "\t\t<baseKV> %.12f </baseKV>\n", bus->baseKV);
    fprintf(f, "\t\t<P> %.12f </P>\n", bus->P);
    fprintf(f, "\t\t<Q> %.12f </Q>\n", bus->Q);
    fprintf(f, "\t\t<V> %.12f </V>\n", bus->V);
    fprintf(f, "\t\t<theta> %.12f </theta>\n", bus->theta);
    fprintf(f, "\t</bus>\n");
    fflush(f);
  }
  fprintf(f, "</buses>\n\n");

  // --------------- Output branches --------------------
  fprintf(f, "<branches>\n");
  for( size_t k = 0 ; k != pws->getBranchCount() ; ++k ){
    // Get branch at pos (intId) k
    Branch const* br = pws->getBranch(k);
    // Write its parameters to the xml file
    fprintf(f, "\t<branch>\n");
    fprintf(f, "\t\t<extId> %u </extId>\n", br->extId);
    fprintf(f, "\t\t<status> %d </status>\n", static_cast<int>( br->status ) );
    fprintf(f, "\t\t<fromBusExtId> %d </fromBusExtId>\n", br->fromBusExtId);
    fprintf(f, "\t\t<toBusExtId> %d </toBusExtId>\n", br->toBusExtId);
    fprintf(f, "\t\t<R> %.12f </R>\n", br->R);
    fprintf(f, "\t\t<X> %.12f </X>\n", br->X);
    fprintf(f, "\t\t<Bfrom> %.12f </Bfrom>\n", br->Bfrom);
    fprintf(f, "\t\t<Bto> %.12f </Bto>\n", br->Bto);
    fprintf(f, "\t\t<Gfrom> %.12f </Gfrom>\n", br->Gfrom);
    fprintf(f, "\t\t<Gto> %.12f </Gto>\n", br->Gto);
    fprintf(f, "\t\t<Xratio> %.12f </Xratio>\n", br->Xratio);
    fprintf(f, "\t\t<Xshift> %.12f </Xshift>\n", br->Xshift);
    fprintf(f, "\t</branch>\n");
    fflush(f);
  }
  fprintf(f, "</branches>\n\n");

  // -------------------- Output generators --------------------
  fprintf(f, "<generators>\n");
  for( size_t k = 0 ; k != pws->getGenCount() ; ++k ){
    // Get generator at pos (intId) k
    Generator const* gen = pws->getGenerator(k);
    // Write its parameters to the xml file
    fprintf(f, "\t<generator>\n");

    fprintf(f, "\t\t<extId> %u </extId>\n", gen->extId);
    fprintf(f, "\t\t<status>%d</status>\n", static_cast<int>(gen->status) );
    fprintf(f, "\t\t<name> %s </name>\n", gen->name.c_str());
    fprintf(f, "\t\t<busExtId> %d </busExtId>\n", gen->busExtId );

    fprintf(f, "\t\t<Pgen> %.12f </Pgen>\n", gen->Pgen);
    fprintf(f, "\t\t<Qgen> %.12f </Qgen>\n", gen->Qgen);
    fprintf(f, "\t\t<Vss_real> %.12f </Vss_real>\n", gen->Vss.real());
    fprintf(f, "\t\t<Vss_imag> %.12f </Vss_imag>\n", gen->Vss.imag());

    fprintf(f, "\t\t<model> %d </model>\n", gen->model);
    fprintf(f, "\t\t<xl> %.12f </xl>\n", gen->xl);
    fprintf(f, "\t\t<ra> %.12f </ra>\n", gen->ra);
    fprintf(f, "\t\t<xd> %.12f </xd>\n", gen->xd);
    fprintf(f, "\t\t<xd_1> %.12f </xd_1>\n", gen->xd_1);
    fprintf(f, "\t\t<xd_2> %.12f </xd_2>\n", gen->xd_2);
    fprintf(f, "\t\t<Td0_1> %.12f </Td0_1>\n", gen->Td0_1);
    fprintf(f, "\t\t<Td0_2> %.12f </Td0_2>\n", gen->Td0_2);
    fprintf(f, "\t\t<xq> %.12f </xq>\n", gen->xq);
    fprintf(f, "\t\t<xq_1> %.12f </xq_1>\n", gen->xq_1);
    fprintf(f, "\t\t<xq_2> %.12f </xq_2>\n", gen->xq_2);
    fprintf(f, "\t\t<Tq0_1> %.12f </Tq0_1>\n", gen->Tq0_1);
    fprintf(f, "\t\t<Tq0_2> %.12f </Tq0_2>\n", gen->Tq0_2);
    fprintf(f, "\t\t<M> %.12f </M>\n", gen->M);
    fprintf(f, "\t\t<D> %.12f </D>\n", gen->D);

    fprintf(f, "\t</generator>\n");
    fflush(f);
  }
  fprintf(f, "</generators>\n\n");

  // --------------- Output loads ---------------
  fprintf(f, "<loads>\n");
  for( size_t k = 0 ; k != pws->getLoadCount() ; ++k ){
    // Get load at pos (intId) k
    Load const* load = pws->getLoad(k);
    // And write its parameters to the xml file
    fprintf(f, "\t<load>\n");

    fprintf(f, "\t\t<extId> %u </extId>\n", load->extId);
    fprintf(f, "\t\t<busExtId> %d </busExtId>\n", load->busExtId);
    fprintf(f, "\t\t<Pdemand> %.12f </Pdemand>\n", load->Pdemand);
    fprintf(f, "\t\t<Qdemand> %.12f </Qdemand>\n", load->Qdemand);
    fprintf(f, "\t\t<Vss_real> %.12f </Vss_real>\n", load->Vss.real());
    fprintf(f, "\t\t<Vss_imag> %.12f </Vss_imag>\n", load->Vss.imag());
    fprintf(f, "\t\t<Vexpa> %.12f </Vexpa>\n", load->Vexpa);
    fprintf(f, "\t\t<Vexpb> %.12f </Vexpb>\n", load->Vexpb);
    fprintf(f, "\t\t<kpf> %.12f </kpf>\n", load->kpf);
    fprintf(f, "\t\t<kqf> %.12f </kqf>\n", load->kqf);

    fprintf(f, "\t</load>\n");
    fflush(f);
  }
  fprintf(f, "</loads>\n\n");
  fprintf(f, "</powersystem>\n");
  fflush(f);
  fclose(f);

  return 0;
}

int io::exportSchematic( string const& filename, PwsSchematicModel const* smd ){

  FILE *f = fopen( filename.c_str(), "w" );
  if ( f == nullptr ) return 1;

  fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n");
  fprintf(f, "<schematic xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n");
  fflush(f);

  size_t mdlId = 0;
  PwsSchematicModelElement const* cd = nullptr;
  // --------------- Write bus information ---------------
  for( mdlId = 0; mdlId != smd->busElements_size(); ++mdlId ){
    cd = smd->elementByIndex(PWSMODELELEMENTTYPE_BUS, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type );
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<x1> %.12f </x1>\n", cd->x1);
    fprintf(f, "\t<y1> %.12f </y1>\n", cd->y1);
    fprintf(f, "\t<x2> %.12f </x2>\n", cd->x2);
    fprintf(f, "\t<y2> %.12f </y2>\n", cd->y2);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  // --------------- Write branch information ---------------
  for( mdlId = 0; mdlId!=smd->branchElements_size(); ++mdlId ){
    cd = smd->elementByIndex(PWSMODELELEMENTTYPE_BR, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type);
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<x1> %.12f </x1>\n", cd->x1);
    fprintf(f, "\t<y1> %.12f </y1>\n", cd->y1);
    fprintf(f, "\t<x2> %.12f </x2>\n", cd->x2);
    fprintf(f, "\t<y2> %.12f </y2>\n", cd->y2);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  // --------------- Write generator information ---------------
  for( mdlId = 0; mdlId!=smd->genElements_size(); ++mdlId ){
    cd = smd->elementByIndex(PWSMODELELEMENTTYPE_GEN, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type);
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<x1> %.12f </x1>\n", cd->x1);
    fprintf(f, "\t<y1> %.12f </y1>\n", cd->y1);
    fprintf(f, "\t<x2> %.12f </x2>\n", cd->x2);
    fprintf(f, "\t<y2> %.12f </y2>\n", cd->y2);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  // --------------- Write load information ---------------
  for( mdlId = 0; mdlId!=smd->loadElements_size(); ++mdlId ){
    cd = smd->elementByIndex(PWSMODELELEMENTTYPE_LOAD, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type);
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<x1> %.12f </x1>\n", cd->x1);
    fprintf(f, "\t<y1> %.12f </y1>\n", cd->y1);
    fprintf(f, "\t<x2> %.12f </x2>\n", cd->x2);
    fprintf(f, "\t<y2> %.12f </y2>\n", cd->y2);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  fprintf(f, "</schematic>\n");
  fflush(f);
  fclose(f);

  return 0;
}

int io::exportMapping( string const& filename, PwsMapperModel const* mmd ){

  FILE *f = fopen( filename.c_str(), "w" );
  if ( f == nullptr ) return 1;

  fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n");
  fprintf(f, "<mapping xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n");
  fflush(f);

  size_t mdlId = 0;
  PwsMapperModelElement const* cd = nullptr;
  // --------------- Write bus information ---------------
  for( mdlId = 0; mdlId != mmd->busElements_size(); ++mdlId ){
    cd = mmd->elementByIndex(PWSMODELELEMENTTYPE_BUS, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type );
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<mapped> %d </mapped>\n", static_cast<int>(cd->mapped));
    fprintf(f, "\t<tab> %d </tab>\n", cd->tab);
    fprintf(f, "\t<row> %d </row>\n", cd->row);
    fprintf(f, "\t<col> %d </col>\n", cd->col);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  // --------------- Write branch information ---------------
  for( mdlId = 0; mdlId!=mmd->branchElements_size(); ++mdlId ){
    cd = mmd->elementByIndex(PWSMODELELEMENTTYPE_BR, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type);
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<mapped> %d </mapped>\n", static_cast<int>(cd->mapped));
    fprintf(f, "\t<tab> %d </tab>\n", cd->tab);
    fprintf(f, "\t<row> %d </row>\n", cd->row);
    fprintf(f, "\t<col> %d </col>\n", cd->col);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  // --------------- Write generator information ---------------
  for( mdlId = 0; mdlId!=mmd->genElements_size(); ++mdlId ){
    cd = mmd->elementByIndex(PWSMODELELEMENTTYPE_GEN, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type);
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<mapped> %d </mapped>\n", static_cast<int>(cd->mapped));
    fprintf(f, "\t<tab> %d </tab>\n", cd->tab);
    fprintf(f, "\t<row> %d </row>\n", cd->row);
    fprintf(f, "\t<col> %d </col>\n", cd->col);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  // --------------- Write load information ---------------
  for( mdlId = 0; mdlId!=mmd->loadElements_size(); ++mdlId ){
    cd = mmd->elementByIndex(PWSMODELELEMENTTYPE_LOAD, mdlId);

    fprintf(f, "<element>\n");
    fprintf(f, "\t<type> %d </type>\n", cd->type);
    fprintf(f, "\t<id> %u </id>\n", cd->extId);
    fprintf(f, "\t<mapped> %d </mapped>\n", static_cast<int>(cd->mapped));
    fprintf(f, "\t<tab> %d </tab>\n", cd->tab);
    fprintf(f, "\t<row> %d </row>\n", cd->row);
    fprintf(f, "\t<col> %d </col>\n", cd->col);
    fprintf(f, "</element>\n");
    fflush(f);
  }

  fprintf(f, "</mapping>\n");
  fflush(f);
  fclose(f);

  return 0;
}

int io::exportScenarioSet( string const& filename, ScenarioSet const* scs ){

  FILE *f = fopen( filename.c_str(), "w" );
  if ( f == nullptr ) return 1;

  fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n");
  fprintf(f, "<scenarioSet xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n");
  fprintf(f, "\n");

  // --------------- Output scenarioSet's general info ---------------
  fprintf(f, "<id> %u </id>\n", scs->extId() );
  fprintf(f, "<name> %s </name>\n", scs->name().c_str() );
  fprintf(f, "<description> %s </description>\n", scs->description().c_str() );
  fprintf(f, "\n");
  fflush(f);

  // --------------- Output scenarios ---------------
  for (auto const& scenario : scs->scenarios){
    fprintf(f, "<scenario>\n");

    fprintf(f, "\t<extId> %u </extId>\n", scenario.extId() );
    fprintf(f, "\t<name> %s </name>\n", scenario.name().c_str() );
    fprintf(f, "\t<description> %s </description>\n", scenario.description().c_str() );
    fprintf(f, "\t<startTime> %.12f </startTime>\n", scenario.startTime() );
    fprintf(f, "\t<stopTime> %.12f </stopTime>\n", scenario.stopTime() );
    fprintf(f, "\t<status> %d </status>\n", scenario.status() );
    fflush(f);

    for ( size_t m = 0 ; m != scenario.getEventSetSize() ; ++m ){
      fprintf(f, "\t<event>\n");
      Event const evn = scenario.getEvent(m);

      fprintf(f, "\t\t<name> %s </name>\n", evn.name().c_str() );
      fprintf(f, "\t\t<time> %.12f </time>\n", evn.time() );
      fprintf(f, "\t\t<description> %s </description>\n", evn.description().c_str() );
      fprintf(f, "\t\t<status> %d </status>\n", evn.status() );
      fprintf(f, "\t\t<element_type> %u </element_type>\n", evn.element_type() );
      fprintf(f,"\t\t<element_extId> %u </element_extId>\n", evn.element_extId());
      fprintf(f, "\t\t<event_type> %u </event_type>\n", evn.event_type() );
      fprintf(f, "\t\t<bool_arg> %d </bool_arg>\n", evn.bool_arg() );
      fprintf(f, "\t\t<double_arg> %.12f </double_arg>\n", evn.double_arg() );
      fprintf(f,"\t\t<double_arg_1> %.12f </double_arg_1>\n", evn.double_arg_1());
      fprintf(f,"\t\t<double_arg_2> %.12f </double_arg_2>\n", evn.double_arg_2());
      fprintf(f,"\t\t<uint_arg> %u </uint_arg>\n", evn.uint_arg());

      fprintf(f, "\t</event>\n");
      fprintf(f, "\n");
      fflush(f);
    }

    fprintf(f, "</scenario>\n");
    fprintf(f, "\n");
    fflush(f);
  }
  fprintf(f, "\n");

  fprintf(f, "</scenarioSet>\n");
  fflush(f);
  fclose(f);

  return 0;
}

/*! \todo for large results chunks it crashes */
int io::exportTDResults( string const& filename, TDResults const* res ){

  // Open file
  FILE *f = fopen( filename.c_str(), "w" );
  if ( f == nullptr ) return 1;

  // Retrieve references to TDResults members
  vector<bool> const& dataExists( res->dataExists() );
  vector<vector<double> > const& data( res->data() );

  // ----- SHA1 digest -----
  fprintf(f, "$$\n");
  //  fprintf(f, "%s\n", res->sha1Digest().c_str() );
  fprintf(f, "%s", res->sha1Digest().c_str() ); // sha1Digest() string has \n

  // ----- Title -----
  fprintf(f, "$$\n");
  fprintf(f, "%s\n", res->title().c_str() );

  // ----- Header section -----
  fprintf(f, "$$\n");
  fprintf(f, "Description %s\n", res->description().c_str() );

  // ----- Format section -----
  fprintf(f, "$$\n");
  fflush(f);
  for ( size_t k = 0 ; k != dataExists.size() ; ++k ){
    if ( !dataExists.at(k) )
      continue;
    fprintf(f, "%s $ ", res->names().at(k).c_str());
    fprintf(f, "%s $ ", res->units().at(k).c_str());
    fprintf(f, "%d $ ", res->identifiers().at(k).elementType);
    fprintf(f, "%d $ ", res->identifiers().at(k).variable);
    fprintf(f, "%u $ ", res->identifiers().at(k).extId);
    fprintf(f, "2 $ 9\n"); // Q2.9 format for all results // TODO change!
    fflush(f);
    auxiliary::stayAlive();
  }

  // ----- Data section -----
  fprintf(f, "$$\n");
  // Find the minimum length of the data vectors
  // Actually all vectors should normally be of the same length
  size_t minDataLength = numeric_limits<int>::max();
  for ( size_t k = 0 ; k != data.size() ; ++k ){
    if ( !dataExists.at(k) )
      continue;
    if ( data.at(k).size() < minDataLength )
      minDataLength = data.at(k).size();
  }
  // Output results to file
  for ( size_t k = 0 ; k != minDataLength ; ++k ){
    for ( size_t m = 0 ; m != data.size() ; ++m ){
      if ( !dataExists.at(m) )
        continue;
      fprintf(f, "%.9f $", data[m][k]);
      fflush(f);
      auxiliary::stayAlive();
    }
    fprintf(f, "\n");
  }

  // ----- Footer section -----
  fprintf(f, "$$\n");
  fprintf(f, "%s\n", res->footer().c_str());
  fflush(f);
  fclose(f);

  return 0;
}

int io::exportCalibrationValues(std::string const& filename_, CalibrationEditor const* cal){


  QString const filename(QString::fromStdString(filename_));
  cout << "Exporting to: " << filename.toStdString() << endl;
  string const fname = filename.toStdString();
  char const* cstr = fname.c_str();
  FILE *f = fopen( cstr, "w");
  if ( f == nullptr ) return 3;

  fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n");
  fprintf(f, "<calibration xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n");

  // --------------- Output devices's info ---------------
  fprintf(f, "<Info>\n");
  fprintf(f, "\t<Name> %s </Name>\n", "Calibration values of devices");
  fprintf(f, "\t<Devicenumber> %zu </Devicenumber>\n", cal->emu()->getUSBDevicesCount());
  fprintf(f, "</Info>\n");
  fflush(f);

  // --------------- Output devices' info ---------------
  fprintf(f, "<Devices>\n");
  if (cal->emu()->getUSBDevicesCount()!= static_cast<size_t>(cal->_master_store.size())){
    cout<< "ERROR" << endl;
    cout<< "Devices connected are more than stored in calibration data stractures" << endl;
    fclose(f);
    remove(cstr);
    return 1;
  }

  for(size_t devid = 0; devid != cal->emu()->getUSBDevicesCount(); ++devid){
    //Check the names' vector for existence of data
    if (cal->_master_store.at(static_cast<int>(devid))->nameData.size()==0){
      cout<<"None test was run, aborting..."<<endl;
      fclose(f);
      remove(cstr);
      return 2;
    }
    if (cal->_master_store.at(static_cast<int>(devid))->nameData[0].size()!=254){
      cout<<"Run all tests before exporting, aborting..."<<endl;
      fclose(f);
      remove(cstr);
      return 0;
    }
    //Take a copy of all device values
    //The vectors look like that:
    // Row1(Real): columns1..n(test1(n1 n2 n3 ... n24) + test2(n1 n2 n3 ... n24) ... test12(n1 n2 n3 ... n7))
    // Row2(Imaginary): columns1..n(test1(n1 n2 n3 ... n24) + test2(n1 n2 n3 ... n24) ... test12(n1 n2 n3 ... n7))

    // Please not the last two tests dont have 24 nodes
    // As well as the gain offset vector are only 48 size long since they have only two test
    // The resistor tests should they are full, they have 254 values for each(real/imag)

    QVector <QVector<double> > offsets = cal->_master_store.at(static_cast<int>(devid))->offsetData;
    QVector <QVector<double> > gains = cal->_master_store.at(static_cast<int>(devid))->gainData;
    QVector <QVector<double> > rab = cal->_master_store.at(static_cast<int>(devid))->rab;
    QVector <QVector<double> > rw = cal->_master_store.at(static_cast<int>(devid))->rw;
    QString const devName = cal->_master_store.at(static_cast<int>(devid))->deviceName;

    QVector <QString> TestNames;
    TestNames.append("ADC");             //0
    TestNames.append("DAC_ADC");    //1

    fprintf(f, "\t<Device>\n");
    fprintf(f, "\t\t<Id> %zu </Id>\n", devid);
    fprintf(f, "\t\t<Name> %s </Name>\n", devName.toStdString().c_str());
    // ----------- Output Nodes's info ---------------
    fprintf(f, "\t\t<Nodes>\n");
    for(size_t node=0; node!=24; ++node){
      fprintf(f, "\t\t\t<Node>\n");
      fprintf(f, "\t\t\t\t<Id> %zu </Id>\n", node);
      fprintf(f, "\t\t\t\t<Data>\n");
      QVector <QString> REAL_IMAG;
      REAL_IMAG.append("Real");
      REAL_IMAG.append("Imag");
      for (size_t ri = 0; ri!=static_cast<size_t>(REAL_IMAG.size()); ++ri){
        fprintf(f, "\t\t\t\t\t<%s>\n", REAL_IMAG[static_cast<int>(ri)].toStdString().c_str());
        // ---------- ADC offset -------
        fprintf(f, "\t\t\t\t\t\t<%s>\n", TestNames[0].toStdString().c_str());
        fprintf(f, "\t\t\t\t\t\t\t<%s> %.12f </%s>\n", string("Offset").c_str(), offsets[static_cast<int>(ri)][static_cast<int>(node)] , string("Offset").c_str());
        fprintf(f, "\t\t\t\t\t\t</%s>\n", TestNames[0].toStdString().c_str());

        // ---------- ADC/DAC offset gain-------
        fprintf(f, "\t\t\t\t\t\t<%s>\n", TestNames[1].toStdString().c_str());
        fprintf(f, "\t\t\t\t\t\t\t<%s> %.12f </%s>\n", string("Offset").c_str() , offsets[static_cast<int>(ri)][static_cast<int>(node+24)] , string("Offset").c_str());
        fprintf(f, "\t\t\t\t\t\t\t<%s> %.12f </%s>\n", string("Gain").c_str() , gains[static_cast<int>(ri)][static_cast<int>(node+24)] , string("Gain").c_str());
        fprintf(f, "\t\t\t\t\t\t</%s>\n", TestNames[1].toStdString().c_str());

        QVector <QString> RESISTORS;
        RESISTORS.append("Convertion");
        RESISTORS.append("Internal");
        RESISTORS.append("P0Chip1-2");
        RESISTORS.append("P1Chip1-2");
        RESISTORS.append("P2Chip1-2");
        RESISTORS.append("P3Chip1-2");
        RESISTORS.append("P0P2Chip3");
        RESISTORS.append("P1P3Chip3");
        //The external
        RESISTORS.append("P0P2EXT"); // Index 8
        RESISTORS.append("P1P3EXT"); // Index 9

        // TestNames have an offset of 2, since there are two test before.

        for (int rt = 0; rt!= (RESISTORS.size()-2); ++rt){ //Remove the ext
          fprintf(f, "\t\t\t\t\t\t<%s>\n", RESISTORS[rt].toStdString().c_str());
          fprintf(f, "\t\t\t\t\t\t\t<rab> %.12f </rab>\n", rab[static_cast<int>(ri)][static_cast<int>(node+static_cast<size_t>(rt)*24)]);
          fprintf(f, "\t\t\t\t\t\t\t<rw> %.12f </rw>\n", rw[static_cast<int>(ri)][static_cast<int>(node+static_cast<size_t>(rt)*24)]);
          fprintf(f, "\t\t\t\t\t\t</%s>\n", RESISTORS[rt].toStdString().c_str());
        }

        if (node==0 || node==1 || node==2 || node==3 || node==4){
          // ---------- P0P2EXT Resistor------- There are only in 7 nodes
          fprintf(f, "\t\t\t\t\t\t<%s>\n", RESISTORS[8].toStdString().c_str());
          fprintf(f, "\t\t\t\t\t\t\t<rab> %.12f </rab>\n", rab[static_cast<int>(ri)][static_cast<int>(node+192)]);
          fprintf(f, "\t\t\t\t\t\t\t<rw> %.12f </rw>\n", rw[static_cast<int>(ri)][static_cast<int>(node+192)]);
          fprintf(f, "\t\t\t\t\t\t</%s>\n", RESISTORS[8].toStdString().c_str());

          // ---------- P1P3EXT Resistor------- There are only in 7 nodes
          fprintf(f, "\t\t\t\t\t\t<%s>\n", RESISTORS[9].toStdString().c_str());
          fprintf(f, "\t\t\t\t\t\t\t<rab> %.12f </rab>\n", rab[static_cast<int>(ri)][static_cast<int>(node+199)]);
          fprintf(f, "\t\t\t\t\t\t\t<rw> %.12f </rw>\n", rw[static_cast<int>(ri)][static_cast<int>(node+199)]);
          fprintf(f, "\t\t\t\t\t\t</%s>\n", RESISTORS[9].toStdString().c_str());

        }
        if (node==6){
          // ---------- P0P2EXT Resistor------- There are only in 7 nodes
          fprintf(f, "\t\t\t\t\t\t<%s>\n", RESISTORS[8].toStdString().c_str());
          fprintf(f, "\t\t\t\t\t\t\t<rab> %.12f </rab>\n", rab[static_cast<int>(ri)][5+192]);
          fprintf(f, "\t\t\t\t\t\t\t<rw> %.12f </rw>\n", rw[static_cast<int>(ri)][5+192]);
          fprintf(f, "\t\t\t\t\t\t</%s>\n", RESISTORS[8].toStdString().c_str());

          // ---------- P1P3EXT Resistor------- There are only in 7 nodes
          fprintf(f, "\t\t\t\t\t\t<%s>\n", RESISTORS[9].toStdString().c_str());
          fprintf(f, "\t\t\t\t\t\t\t<rab> %.12f </rab>\n", rab[static_cast<int>(ri)][5+199]);
          fprintf(f, "\t\t\t\t\t\t\t<rw> %.12f </rw>\n", rw[static_cast<int>(ri)][5+199]);
          fprintf(f, "\t\t\t\t\t\t</%s>\n", RESISTORS[9].toStdString().c_str());

        }
        if (node==12){
          // ---------- P0P2EXT Resistor------- There are only in 7 nodes
          fprintf(f, "\t\t\t\t\t\t<%s>\n", RESISTORS[8].toStdString().c_str());
          fprintf(f, "\t\t\t\t\t\t\t<rab> %.12f </rab>\n", rab[static_cast<int>(ri)][6+192]);
          fprintf(f, "\t\t\t\t\t\t\t<rw> %.12f </rw>\n", rw[static_cast<int>(ri)][6+192]);
          fprintf(f, "\t\t\t\t\t\t</%s>\n", RESISTORS[8].toStdString().c_str());


          // ---------- P1P3EXT Resistor------- There are only in 7 nodes
          fprintf(f, "\t\t\t\t\t\t<%s>\n", RESISTORS[9].toStdString().c_str());
          fprintf(f, "\t\t\t\t\t\t\t<rab> %.12f </rab>\n", rab[static_cast<int>(ri)][6+199]);
          fprintf(f, "\t\t\t\t\t\t\t<rw> %.12f </rw>\n", rw[static_cast<int>(ri)][6+199]);
          fprintf(f, "\t\t\t\t\t\t</%s>\n", RESISTORS[9].toStdString().c_str());

        }
        fprintf(f, "\t\t\t\t\t</%s>\n", REAL_IMAG[static_cast<int>(ri)].toStdString().c_str());
      } //Real Imag write finish here
      fprintf(f, "\t\t\t\t</Data>\n");
      fprintf(f, "\t\t\t</Node>\n");
    } // Nodes finish here
    fprintf(f, "\t\t</Nodes>\n");
    fprintf(f, "\t</Device>\n");
  }//End of the devices
  fprintf(f, "</Devices>\n\n");
  fprintf(f, "</calibration>\n");

  fflush(f);
  fclose(f);
  return 0;

}

namespace {

// Keeps the first error libxml2 reports. libxml2 2.12 made the error const.
#if LIBXML_VERSION >= 21200
void storeFirstError(void* userData, const xmlError* error){
#else
void storeFirstError(void* userData, xmlErrorPtr error){
#endif
  auto* first = static_cast<xmlError*>(userData);
  if (first->code == XML_ERR_OK && error != nullptr)
    xmlCopyError(const_cast<xmlErrorPtr>(error), first);
}

void printError(xmlError const& error){
  QString const message = QString::fromUtf8(error.message ? error.message : "").trimmed();
  cout << "Error '" << message.toStdString() << "' at line " << error.line;
  if (error.int2 > 0)
    cout << ", column " << error.int2;
  cout << "." << endl;
}

bool readFile(QString const& path, QByteArray& data){
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
    return false;
  data = file.readAll();
  return true;
}

} // end of unnamed namespace

int io::validateSchema(string const& xsdPath_, string const& xmlPath_){
  QString const xsdPath(QString::fromStdString(xsdPath_));
  QString const xmlPath(QString::fromStdString(xmlPath_));

  // Read both files through Qt, so that resource paths (":/...") and
  // non-ASCII file names work
  QByteArray schemaData, instanceData;
  if (!readFile(xsdPath, schemaData)){
    cout << "XML schema " << xsdPath_ << " cannot be read." << endl;
    return 1;
  }
  if (!readFile(xmlPath, instanceData)){
    cout << "XML file " << xmlPath_ << " cannot be read." << endl;
    return 1;
  }

  xmlError error;
  memset(&error, 0, sizeof(error));
  xmlSetStructuredErrorFunc(&error, storeFirstError);

  // Parse the schema
  xmlSchemaPtr schema = nullptr;
  xmlSchemaParserCtxtPtr parserCtxt =
      xmlSchemaNewMemParserCtxt(schemaData.constData(), schemaData.size());
  if (parserCtxt){
    schema = xmlSchemaParse(parserCtxt);
    xmlSchemaFreeParserCtxt(parserCtxt);
  }

  int ans = 1;
  if (schema == nullptr){
    cout << "XML schema is invalid." << endl;
    printError(error);
  } else {
    // Parse and validate the XML instance; no network access
    xmlDocPtr doc = xmlReadMemory(instanceData.constData(), instanceData.size(),
                                  nullptr, nullptr, XML_PARSE_NONET);
    int valid = -1;
    if (doc){
      xmlSchemaValidCtxtPtr validCtxt = xmlSchemaNewValidCtxt(schema);
      if (validCtxt){
        valid = xmlSchemaValidateDoc(validCtxt, doc);
        xmlSchemaFreeValidCtxt(validCtxt);
      }
      xmlFreeDoc(doc);
    }
    if (valid == 0){
      cout << "XML instance validation was successful." << endl;
      ans = 0;
    } else {
      cout << "XML instance is invalid." << endl;
      printError(error);
    }
    xmlSchemaFree(schema);
  }

  xmlSetStructuredErrorFunc(nullptr, nullptr);
  xmlResetError(&error);
  return ans;
}
