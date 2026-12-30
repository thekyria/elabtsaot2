
#include "crashreportsdialog.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QObject>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>

using namespace elabtsaot;

namespace {

QString explanation(){
  return QStringLiteral(
      "<h3>Send a report when elab-tsaot2 crashes?</h3>"
      "<p>Crash reports help to find and fix errors. They go to the "
      "developer, through the service Sentry (sentry.io), which stores them "
      "in the European Union. Nothing is sent unless you agree, and only "
      "crashes are reported, not how you use the application.</p>"
      "<p>A crash report contains:</p>"
      "<ul>"
      "<li>where in the program it crashed, and the versions of elab-tsaot2, "
      "its libraries and Windows</li>"
      "<li>parts of the program's memory, which can include <b>parts of the "
      "data you were working on</b></li>"
      "<li>some settings of Windows (environment variables) and the names of "
      "folders, which usually include <b>your Windows user name</b></li>"
      "<li>a random number that identifies this installation</li>"
      "</ul>"
      "<p>Like any internet service, Sentry sees your IP address, and "
      "derives your approximate location (city) from it. Your files are not "
      "attached.</p>"
      "<p>You can change your answer at any time in <b>Help &gt; Crash "
      "reports</b>. If you switch them off, reports not sent yet are "
      "deleted.</p>");
}

QString status(CrashReportsDialog::Answer before){
  switch (before) {
    case CrashReportsDialog::Answer::SEND:
      return QStringLiteral("Crash reports are on.");
    case CrashReportsDialog::Answer::DO_NOT_SEND:
      return QStringLiteral("Crash reports are off.");
    case CrashReportsDialog::Answer::NONE:
      break;
  }
  return QStringLiteral("Crash reports are off, as you have not answered yet.");
}

} // end of anonymous namespace

CrashReportsDialog::CrashReportsDialog(Answer before, QWidget* parent) : QDialog(parent){
  setWindowTitle("Crash reports");

  auto* text = new QLabel(explanation());
  text->setObjectName("explanation");
  text->setWordWrap(true);
  // The layout does not ask for the height of wrapped text, and would cut it
  constexpr int WIDTH = 560;
  text->setFixedWidth(WIDTH);
  text->setMinimumHeight(text->heightForWidth(WIDTH));

  auto* current = new QLabel(status(before));
  current->setObjectName("status");

  auto* buttons = new QDialogButtonBox();
  QPushButton* send = buttons->addButton("Send crash reports", QDialogButtonBox::ActionRole);
  send->setObjectName("send");
  QPushButton* doNotSend = buttons->addButton("Do not send", QDialogButtonBox::ActionRole);
  doNotSend->setObjectName("doNotSend");
  // So that pressing Enter does not agree by accident
  send->setAutoDefault(false);
  doNotSend->setDefault(true);
  connect(send, &QPushButton::clicked, this, [this]{ emit answered(true); accept(); });
  connect(doNotSend, &QPushButton::clicked, this, [this]{ emit answered(false); accept(); });

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(text);
  layout->addWidget(current);
  layout->addWidget(buttons);
}
