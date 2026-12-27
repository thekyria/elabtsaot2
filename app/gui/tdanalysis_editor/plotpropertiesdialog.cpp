
#include "plotpropertiesdialog.h"
using namespace elabtsaot;

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <QGroupBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QBoxLayout>

#include <qwt_plot.h>
#include <qwt_text.h>
#include <qwt_scale_div.h>
#include <qwt_plot_layout.h>
#include <qwt_plot_curve.h> // IWYU pragma: keep
#include <qwt_series_data.h> // IWYU pragma: keep
#include <qwt_legend.h> // IWYU pragma: keep

#include <limits>
using std::numeric_limits;

PlotPropertiesDialog::PlotPropertiesDialog( QwtPlot& plot ) : _plot(plot) {}
//PlotPropertiesDialog::PlotPropertiesDialog( QwtPlot& plot,
//                                            TDResultsPlotProperties& tdrpp ) :
//  _plot(plot), _tdrpp(tdrpp){}

int PlotPropertiesDialog::exec(){

  auto* dialog = new QDialog();
  dialog->setWindowTitle("Plot properties");
  auto* mainLay = new QVBoxLayout();
  dialog->setLayout( mainLay );

  auto* nameLay = new QHBoxLayout();
  mainLay->addLayout( nameLay );
  auto* nameLabel = new QLabel("Name");
  nameLay->addWidget( nameLabel );
  auto* nameForm = new QLineEdit( _plot.title().text() );
  nameLay->addWidget( nameForm );

  auto* legendLay = new QHBoxLayout();
  mainLay->addLayout( legendLay );
  auto* legendLabel = new QLabel("Legend");
  legendLay->addWidget( legendLabel );
  legendCheck = new QCheckBox("On");
  legendLay->addWidget( legendCheck );
  legendCheck->setChecked( !_plot.legend()->isHidden() );
  legendPosCombo = new QComboBox();
  legendLay->addWidget( legendPosCombo );
  legendPosCombo->addItem( "Left", QwtPlot::LeftLegend );
  legendPosCombo->addItem( "Right", QwtPlot::RightLegend );
  legendPosCombo->addItem( "Bottom", QwtPlot::BottomLegend );
  legendPosCombo->addItem( "Top", QwtPlot::TopLegend );
  connect(legendCheck, &QCheckBox::toggled,
          this, &PlotPropertiesDialog::legendCheckChanged);

  // Horizontal (x-) axis options
  auto* xAxisBox = new QGroupBox();
  mainLay->addWidget( xAxisBox );
  auto* xAxisLay = new QVBoxLayout();
  xAxisBox->setLayout( xAxisLay );

  auto* xNameLay = new QHBoxLayout();
  xAxisLay->addLayout( xNameLay );
  auto* xNameLabel = new QLabel("x-axis name");
  xNameLay->addWidget(xNameLabel);
  auto* xNameForm=new QLineEdit(_plot.axisTitle(QwtPlot::xBottom).text());
  xNameLay->addWidget( xNameForm );

  auto* xMinLay = new QHBoxLayout();
  xAxisLay->addLayout( xMinLay );
  auto* xMinLabel = new QLabel("x-axis min");
  xMinLay->addWidget(xMinLabel);
  xMinForm = new QDoubleSpinBox();
  xMinLay->addWidget( xMinForm );
//  xMinForm->setRange( -numeric_limits<double>::max(),
//                      numeric_limits<double>::max() );
  xMinForm->setDecimals( 3 );
  xMinForm->setValue( _plot.axisScaleDiv(QwtPlot::xBottom).lowerBound() );
  connect(xMinForm, qOverload<double>(&QDoubleSpinBox::valueChanged),
          this, &PlotPropertiesDialog::xMinValueChanged);

  auto* xMaxLay = new QHBoxLayout();
  xAxisLay->addLayout( xMaxLay );
  auto* xMaxLabel = new QLabel("x-axis max");
  xMaxLay->addWidget(xMaxLabel);
  xMaxForm = new QDoubleSpinBox();
  xMaxLay->addWidget( xMaxForm );
//  xMaxForm->setRange( -numeric_limits<double>::max(),
//                      numeric_limits<double>::max() );
  xMaxForm->setDecimals( 3 );
  xMaxForm->setValue( _plot.axisScaleDiv(QwtPlot::xBottom).upperBound() );
  connect(xMaxForm, qOverload<double>(&QDoubleSpinBox::valueChanged),
          this, &PlotPropertiesDialog::xMaxValueChanged);

  // Vertical (y-) axis options
  auto* yAxisBox = new QGroupBox();
  mainLay->addWidget( yAxisBox );
  auto* yAxisLay = new QVBoxLayout();
  yAxisBox->setLayout( yAxisLay );

  auto* yNameLay = new QHBoxLayout();
  yAxisLay->addLayout( yNameLay );
  auto* yNameLabel = new QLabel("y-axis name");
  yNameLay->addWidget(yNameLabel);
  auto* yNameForm=new QLineEdit(_plot.axisTitle(QwtPlot::yLeft).text());
  yNameLay->addWidget( yNameForm );

  auto* yMinLay = new QHBoxLayout();
  yAxisLay->addLayout( yMinLay );
  auto* yMinLabel = new QLabel("y-axis min");
  yMinLay->addWidget(yMinLabel);
  yMinForm = new QDoubleSpinBox();
  yMinLay->addWidget( yMinForm );
  yMinForm->setRange( -numeric_limits<double>::max(),
                      numeric_limits<double>::max() );
  yMinForm->setDecimals( 3 );
  yMinForm->setValue( _plot.axisScaleDiv(QwtPlot::yLeft).lowerBound() );
  connect(yMinForm, qOverload<double>(&QDoubleSpinBox::valueChanged),
          this, &PlotPropertiesDialog::yMinValueChanged);

  auto* yMaxLay = new QHBoxLayout();
  yAxisLay->addLayout( yMaxLay );
  auto* yMaxLabel = new QLabel("y-axis max");
  yMaxLay->addWidget(yMaxLabel);
  yMaxForm = new QDoubleSpinBox();
  yMaxLay->addWidget( yMaxForm );
  yMaxForm->setRange( -numeric_limits<double>::max(),
                      numeric_limits<double>::max() );
  yMaxForm->setDecimals( 3 );
  yMaxForm->setValue( _plot.axisScaleDiv(QwtPlot::yLeft).upperBound() );
  connect(yMaxForm, qOverload<double>(&QDoubleSpinBox::valueChanged),
          this, &PlotPropertiesDialog::yMaxValueChanged);

  // Ok & Cancel buttons
  auto* buttonLay = new QHBoxLayout();
  mainLay->addLayout( buttonLay );
  auto* okb = new QPushButton("OK");
  buttonLay->addWidget( okb );
  dialog->connect(okb, &QPushButton::clicked, dialog, &QDialog::accept);
  auto* cancelb = new QPushButton("Cancel");
  buttonLay->addWidget( cancelb );
  dialog->connect(cancelb, &QPushButton::clicked, dialog, &QDialog::reject);

  if ( dialog->exec() ){
    // Dialog executed properly
    _plot.setTitle( nameForm->text() );
    _plot.legend()->setHidden( !legendCheck->isChecked() );
    _plot.plotLayout()->setLegendPosition( static_cast<QwtPlot::LegendPosition>(
            legendPosCombo->itemData(legendPosCombo->currentIndex()).toInt()) );
    _plot.setAxisTitle( QwtPlot::xBottom, xNameForm->text() );
    _plot.setAxisScale( QwtPlot::xBottom, xMinForm->value(), xMaxForm->value());
    _plot.setAxisTitle( QwtPlot::yLeft, yNameForm->text() );
    _plot.setAxisScale( QwtPlot::yLeft, yMinForm->value(), yMaxForm->value() );

    return 0;

  } else {
    // Dialog failed
    return 1;
  }
  return 0;
}

void PlotPropertiesDialog::legendCheckChanged( bool val ){
  legendPosCombo->setEnabled( val );
  return;
}

void PlotPropertiesDialog::xMinValueChanged( double val ){
  if ( val > xMaxForm->value() )
    xMaxForm->setValue( val );
  return;
}

void PlotPropertiesDialog::xMaxValueChanged( double val ){
  if ( val < xMinForm->value() )
    xMinForm->setValue( val );
  return;
}

void PlotPropertiesDialog::yMinValueChanged( double val ){
  if ( val > yMaxForm->value() )
    yMaxForm->setValue( val );
  return;
}

void PlotPropertiesDialog::yMaxValueChanged( double val ){
  if ( val < yMinForm->value() )
    yMinForm->setValue( val );
  return;
}
