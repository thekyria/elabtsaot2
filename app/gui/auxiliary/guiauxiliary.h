
#ifndef GUIAUXILIARY_H
#define GUIAUXILIARY_H

#include <string>
#include <QString>

namespace elabtsaot::guiauxiliary {

QString askFileName(const QString& ext , bool read);
int askInt(QString const& title, int& val, int const& min, int const& max);
int askDouble(QString const& title, double& v);
int askString(QString const& title, std::string& v);

} // end of namespace elabtsaot::guiauxiliary

#endif // GUIAUXILIARY_H
