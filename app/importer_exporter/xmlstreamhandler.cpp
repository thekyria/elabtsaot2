
#include "xmlstreamhandler.h"
using namespace elabtsaot;

#include <QIODevice>
#include <QXmlStreamReader>

bool XmlStreamHandler::parse(QIODevice* device){
  _errorString.clear();
  if (device == nullptr){
    _errorString = "no input";
    return false;
  }
  if (!device->isOpen() && !device->open(QIODevice::ReadOnly)){
    _errorString = device->errorString();
    return false;
  }

  QXmlStreamReader xml(device);
  while (!xml.atEnd()){
    bool ok = true;
    switch (xml.readNext()){
    case QXmlStreamReader::StartElement:
      ok = startElement(xml.qualifiedName().toString());
      break;
    case QXmlStreamReader::EndElement:
      ok = endElement(xml.qualifiedName().toString());
      break;
    case QXmlStreamReader::Characters:
      ok = characters(xml.text().toString());
      break;
    default:
      break;
    }
    if (!ok){
      xml.raiseError("rejected by the import handler");
      break;
    }
  }

  if (xml.hasError()){
    _errorString = QString("%1 at line %2, column %3")
        .arg(xml.errorString()).arg(xml.lineNumber()).arg(xml.columnNumber());
    return false;
  }
  return true;
}

QString XmlStreamHandler::errorString() const{ return _errorString; }
