
#include "aboutdialog.h"

#include "versioninfo.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QIODevice>
#include <QLabel>
#include <QObject>
#include <QRegion> // for QIODevice::OpenMode, as the include check sees it
#include <QString>
#include <QTabWidget>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>
#include <QtGlobal>

using namespace elabtsaot;

namespace {

QString readText(QString const& path){
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
    return {};
  return QString::fromUtf8(file.readAll());
}

// A read-only text page that opens web links in the system's browser
QTextBrowser* makeTextPage(){
  auto* page = new QTextBrowser();
  page->setOpenLinks(false);
  QObject::connect(page, &QTextBrowser::anchorClicked, page, [](QUrl const& url){
    // Relative links are to files of the source repository: open this
    // version's on GitHub
    QUrl const repository(
        QStringLiteral("https://github.com/thekyria/elabtsaot2/blob/v%1/")
            .arg(versioninfo::application()));
    QDesktopServices::openUrl(repository.resolved(url));
  });
  return page;
}

QString versionsText(){
  QString const cyusb = QString::fromStdString(versioninfo::cyusb());
  return QStringLiteral(
      "<h2>elab-tsaot2 %1</h2>"
      "<p>CyUSB library: %2<br>Qt: %3</p>"
      "<p>Power system transient stability, on a computer or on the ELAB "
      "hardware emulator.<br>Electronics Laboratory, Ecole Polytechnique "
      "Federale de Lausanne.</p>")
      .arg(versioninfo::application(),
           cyusb.isEmpty() ? QStringLiteral("not built in") : cyusb,
           qVersion());
}

// The Windows package has the complete notices, with every component's version
// and license text, next to the executable. Other builds show the summary
// compiled in from THIRD-PARTY-NOTICES.md.
QTextBrowser* makeNoticesPage(){
  QTextBrowser* page = makeTextPage();
  QString const packaged = readText(
      QCoreApplication::applicationDirPath() + "/THIRD-PARTY-NOTICES.txt");
  if (packaged.isEmpty())
    page->setMarkdown(readText(":/notices/THIRD-PARTY-NOTICES.md"));
  else
    page->setPlainText(packaged);
  return page;
}

} // end of anonymous namespace

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent){
  setWindowTitle("About elab-tsaot2");
  resize(760, 520);

  auto* versions = new QLabel(versionsText());
  versions->setObjectName("versions");
  versions->setWordWrap(true);
  versions->setTextInteractionFlags(Qt::TextSelectableByMouse);
  versions->setAlignment(Qt::AlignTop | Qt::AlignLeft);

  QTextBrowser* license = makeTextPage();
  license->setObjectName("license");
  license->setPlainText(readText(":/notices/LICENSE"));

  QTextBrowser* notices = makeNoticesPage();
  notices->setObjectName("notices");

  auto* tabs = new QTabWidget();
  tabs->addTab(versions, "About");
  tabs->addTab(license, "License");
  tabs->addTab(notices, "Third-party notices");

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(tabs);
  layout->addWidget(buttons);
}
