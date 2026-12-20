/*!
\file xmlstreamhandler.h
\brief Definition file for class XmlStreamHandler

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federale de Lausanne.
*/

#ifndef XMLSTREAMHANDLER_H
#define XMLSTREAMHANDLER_H

#include <QString>
class QIODevice;

namespace elabtsaot{

//! Base class of the XML import handlers
/*! parse() reads a document with QXmlStreamReader and passes each element's
  start, text and end to the handler, in document order, as the SAX interface
  (QXmlDefaultHandler) the handlers were first written for did. */
class XmlStreamHandler{

 public:

  virtual ~XmlStreamHandler() = default;

  //! Parses the whole document from device, opening it if needed
  /*! Returns false if the document is not well-formed or a handler function
    returns false; errorString() then says why. */
  bool parse(QIODevice* device);
  QString errorString() const;

 protected:

  //! Called at each start tag, with the element's qualified name
  virtual bool startElement(QString const& qName) = 0;
  //! Called at each end tag, with the element's qualified name
  virtual bool endElement(QString const& qName) = 0;
  //! Called with text between tags, including whitespace-only text
  virtual bool characters(QString const& ch) = 0;

 private:

  QString _errorString;

};

} // end of namespace elabtsaot

#endif // XMLSTREAMHANDLER_H
