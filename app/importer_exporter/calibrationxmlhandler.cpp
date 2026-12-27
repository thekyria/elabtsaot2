#include "calibrationxmlhandler.h"
using namespace elabtsaot;
#include "calibrationeditor.h"

#include <QFile>
#include <QDomDocument>
#include <QDomElement>
#include <QDomNode>
#include <QFileDevice>
#include <QObject>
#include <QVector>

#include <iostream>
#include <cstddef>
#include <string>
using std::cout;
using std::endl;
using std::string;


CalibrationXMLHandler::CalibrationXMLHandler(QFile* file, CalibrationEditor* cal):
    _cal(cal), _xmlfile(file), _doc("XMLFile") {}

CalibrationXMLHandler::~CalibrationXMLHandler() = default;

int CalibrationXMLHandler::importfile(){
  bool ansBool = _xmlfile->open(QIODevice::ReadOnly);
  if(!ansBool) return 1;

  // Qt 6.8 returns a ParseResult here, which converts to bool explicitly
  ansBool = static_cast<bool>(_doc.setContent(_xmlfile));
  if(!ansBool) { _xmlfile->close(); return 2; }

  _xmlfile->close();
  return 0;
}

int CalibrationXMLHandler::importXML(){

  QDomElement const root = _doc.documentElement(); //Take the root
  QDomNode n1,n2,n3,node, n5,realimag,test, data; //6 nodes

  n1 = root.firstChild(); //<Info>
  QString const checkname = "Calibration values of devices";
  QString const xmlname = n1.namedItem("Name").toElement().text().trimmed();
  if ( xmlname != checkname)
    return 1;
  cout << "Number of devices in XML: " << n1.namedItem("Devicenumber").toElement().text().toStdString() <<endl;
  n1 = n1.nextSibling(); //<Devices>
  n2 = n1.firstChild(); //<Device>
  QVector<bool> imported(_cal->_master_store.size(), false); //Track the correctly imported device values
  while( !n2.isNull() ) { //Enumerate the devices

    size_t devid = 0;
    n3 = n2.namedItem("Name");
    string const name = n3.toElement().text().trimmed().toStdString();

    //Try to map the detected devices by the calibration module with the xml stored ones
    bool flagfound = false;

    for(size_t k=0; k!= static_cast<size_t>(_cal->_master_store.size()); ++k){
      if (_cal->_master_store[static_cast<int>(k)]->deviceName.toStdString() == name){
        devid = k; //Device found
        flagfound = true;
        break;
      }
    }
    //This device of XML is not connected
    if (!flagfound){//Going to next XML device
      cout << "Device with name: "<< name << " in XML is ignored due to no USB connection with it" << endl;
      n2 = n2.nextSibling(); //First peak the next one
      continue;
    }

    //Resize to accept both real and imag
    _cal->_master_store[static_cast<int>(devid)]->nameData.resize(2);
    _cal->_master_store[static_cast<int>(devid)]->offsetData.resize(2);
    _cal->_master_store[static_cast<int>(devid)]->gainData.resize(2);
    _cal->_master_store[static_cast<int>(devid)]->rab.resize(2);
    _cal->_master_store[static_cast<int>(devid)]->rw.resize(2);


    cout << "Importing device: " << devid << " with name " <<  name << endl;
    n3 = n2.namedItem("Nodes"); //Nodes


    QVector<QString> TEST_NAMES;
    TEST_NAMES.append("ADC");//0
    TEST_NAMES.append("DAC_ADC"); //1
    TEST_NAMES.append("Convertion");//2
    TEST_NAMES.append("Internal");//3
    TEST_NAMES.append("P0Chip1-2");//4
    TEST_NAMES.append("P1Chip1-2");//5
    TEST_NAMES.append("P2Chip1-2");//6
    TEST_NAMES.append("P3Chip1-2");//7
    TEST_NAMES.append("P0P2Chip3");//8
    TEST_NAMES.append("P1P3Chip3");//9
    TEST_NAMES.append("P0P2EXT");//10
    TEST_NAMES.append("P1P3EXT");//11

    QVector <QString> REAL_IMAG;
    REAL_IMAG.append("Real");
    REAL_IMAG.append("Imag");



    for(size_t i=0; i!=static_cast<size_t>(TEST_NAMES.size()); ++i){
      node = n3.namedItem("Node"); //Node
      while( !node.isNull() ) //Enumerate the nodes
      {
        QString const nodeid(node.namedItem("Id").toElement().text());
        n5 = node.namedItem("Data"); //Data
        for (size_t ri = 0; ri!=static_cast<size_t>(REAL_IMAG.size()); ++ri){
          realimag = n5.namedItem(REAL_IMAG[static_cast<int>(ri)]);

          test = realimag.namedItem(TEST_NAMES[static_cast<int>(i)]);

          if (!test.isNull()){
            QString testname(TEST_NAMES[static_cast<int>(i)]);
            data = test.namedItem("Offset");
            if (!data.isNull()){
              _cal->_master_store[static_cast<int>(devid)]->nameData[static_cast<int>(ri)].append(testname.append(" ").append(REAL_IMAG[static_cast<int>(ri)]).append(" ").append(" of node ").append(nodeid));
              _cal->_master_store[static_cast<int>(devid)]->offsetData[static_cast<int>(ri)].append(data.toElement().text().toDouble());
            }
            data = test.namedItem("Gain");
            if (!data.isNull()){//Only second has gain, the first is just 0
              _cal->_master_store[static_cast<int>(devid)]->gainData[static_cast<int>(ri)].append(data.toElement().text().toDouble());
            }else if(data.isNull() && i ==0){
              _cal->_master_store[static_cast<int>(devid)]->gainData[static_cast<int>(ri)].append(0); //Zero for the first test
            }

            data = test.namedItem("rab");
            if (!data.isNull()){
              _cal->_master_store[static_cast<int>(devid)]->nameData[static_cast<int>(ri)].append(testname.append(" ").append(REAL_IMAG[static_cast<int>(ri)]).append(" ").append(" of node ").append(nodeid));
              _cal->_master_store[static_cast<int>(devid)]->rab[static_cast<int>(ri)].append(data.toElement().text().toDouble());
            }
            data = test.namedItem("rw");
            if (!data.isNull()){
              _cal->_master_store[static_cast<int>(devid)]->rw[static_cast<int>(ri)].append(data.toElement().text().toDouble());
            }
          }
        }
        node = node.nextSibling(); //Next Node
      }
    }
    imported[static_cast<int>(devid)] = true; //Set the flag as imported
    n2 = n2.nextSibling(); //Next device
  }
  for (size_t k=0; k!=static_cast<size_t>(imported.size()); ++k){
    if (!imported.at(static_cast<int>(k))){
      cout << "Device " << _cal->_master_store.at(static_cast<int>(k))->deviceName.toStdString() << " was not found in XML file";
      cout << ", default values will be used for it." << endl;
    }
    else{
      cout << "Device " << _cal->_master_store.at(static_cast<int>(k))->deviceName.toStdString() << " was found in XML file and is imported" << endl;
    }
  }
  return 0;
}
