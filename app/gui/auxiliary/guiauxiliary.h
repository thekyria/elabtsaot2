
#ifndef GUIAUXILIARY_H
#define GUIAUXILIARY_H

#include <string>
#include <QString>

namespace elabtsaot::guiauxiliary {

QString askFileName(QString const& ext , bool read);
int askInt(QString const& title, int& val, int const& min, int const& max);
int askString(QString const& title, std::string& v);

} // end of namespace elabtsaot::guiauxiliary

#endif // GUIAUXILIARY_H
