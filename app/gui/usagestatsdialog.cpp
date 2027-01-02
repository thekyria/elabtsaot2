#include "usagestatsdialog.h"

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
      "<h3>elab-tsaot2 counts which parts of it are used</h3>"
      "<p>This shows the developer which parts to work on. The counts go to "
      "the service PostHog (posthog.com), which stores them in the European "
      "Union. This is <b>on unless you turn it off</b>. Nothing is sent before "
      "you close this window.</p>"
      "<p>What is sent:</p>"
      "<ul>"
      "<li>that the application was started, and which views were opened, "
      "with the date and time</li>"
      "<li>the versions of elab-tsaot2 and of the operating system</li>"
      "<li>a random number that identifies this installation</li>"
      "</ul>"
      "<p><b>Nothing about your data</b>: no files, file names, folders, "
      "networks or results. Like any internet service, PostHog sees your IP "
      "address when it receives the counts.</p>"
      "<p>You can change this at any time in <b>Help &gt; Usage "
      "statistics</b>. If you turn it off, counts not sent yet are "
      "deleted.</p>");
}

} // end of anonymous namespace

UsageStatsDialog::UsageStatsDialog(bool on, QWidget* parent) : QDialog(parent){
  setWindowTitle("Usage statistics");

  auto* text = new QLabel(explanation());
  text->setObjectName("explanation");
  text->setWordWrap(true);
  // The layout does not ask for the height of wrapped text, and would cut it
  constexpr int WIDTH = 560;
  text->setFixedWidth(WIDTH);
  text->setMinimumHeight(text->heightForWidth(WIDTH));

  auto* current = new QLabel(on ? "Usage statistics are on."
                                : "Usage statistics are off.");

  auto* buttons = new QDialogButtonBox();
  QPushButton* keep = buttons->addButton(on ? "Keep on" : "Turn on",
                                         QDialogButtonBox::ActionRole);
  keep->setObjectName("on");
  QPushButton* off = buttons->addButton(on ? "Turn off" : "Keep off",
                                        QDialogButtonBox::ActionRole);
  off->setObjectName("off");
  (on ? keep : off)->setDefault(true);
  connect(keep, &QPushButton::clicked, this, [this]{ emit answered(true); accept(); });
  connect(off, &QPushButton::clicked, this, [this]{ emit answered(false); accept(); });
  connect(this, &QDialog::rejected, this, [this, on]{ emit answered(on); });

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(text);
  layout->addWidget(current);
  layout->addWidget(buttons);
}
