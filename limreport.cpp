#include "limreport.h"
#include "ui_limreport.h"
//#include <QSqlDatabase>
#include <QDir>
#include <QDebug>
#include <QStringList>
#include <QStringListModel>
#if (QT_VERSION < QT_VERSION_CHECK(5, 15, 1))
#include <QDesktopWidget>
#else
#include <QScreen>
#endif

LimReport::LimReport(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::LimReport)
{
    ui->setupUi(this);

    m_preview = report.createPreviewWidget();
    m_scalePercent = new QComboBox(this);
    m_pageNavigator = new QSpinBox(this);

    m_pageNavigator->setPrefix(tr("Page :"));
    ui->toolBar->insertWidget(ui->actionZoom_Out,m_scalePercent);
    ui->toolBar->insertWidget(ui->actionNext_Page,m_pageNavigator);
    connect(m_scalePercent, SIGNAL(currentIndexChanged(QString)), this, SLOT(scaleComboboxChanged(QString)));
    connect(m_pageNavigator, SIGNAL(valueChanged(int)), this, SLOT(slotPageNavigatorChanged(int)));
    ui->groupBox_2->layout()->addWidget(m_preview);
    //    buildReportsTree(QApplication::applicationDirPath()+"/docs/", ui->treeWidget);
    buildReportsTree("ini/report/", ui->treeWidget);
    connect(ui->actionZoomIn, SIGNAL(triggered()), m_preview, SLOT(zoomIn()));
    connect(ui->actionZoom_Out, SIGNAL(triggered()), m_preview, SLOT(zoomOut()));
    connect(ui->actionFirst_Page, SIGNAL(triggered()), m_preview, SLOT(firstPage()));
    connect(ui->actionPrior_Page, SIGNAL(triggered()), m_preview, SLOT(priorPage()));
    connect(ui->actionNext_Page, SIGNAL(triggered()), m_preview, SLOT(nextPage()));
    connect(ui->actionLast_Page, SIGNAL(triggered()), m_preview, SLOT(lastPage()));
    connect(m_preview,SIGNAL(scalePercentChanged(int)), this, SLOT(slotScalePercentChanged(int)));
    //connect(ui->cbScalePercent, SIGNAL(currentIndexChanged(QString)), this, SLOT(scaleComboboxChanged(QString)));
    connect(ui->actionFit_Width, SIGNAL(triggered()), m_preview, SLOT(fitWidth()));
    connect(ui->actionFit_Page, SIGNAL(triggered()), m_preview, SLOT(fitPage()));
    connect(m_preview, SIGNAL(pagesSet(int)), this, SLOT(slotPagesSet(int)));
    connect(m_preview, SIGNAL(pageChanged(int)), this, SLOT(slotPageChanged(int)));
    connect(ui->actionExport_to_PDF, SIGNAL(triggered()), m_preview, SLOT(printToPDF()));
    connect(ui->actionPrint_Report, SIGNAL(triggered()), m_preview, SLOT(print()));
    connect(ui->actionDesign_Report, SIGNAL(triggered()), this, SLOT(slotDesignReport()));
    connect(ui->actionOne_to_One, SIGNAL(triggered()), this, SLOT(slotOneToOne()));
    initPercentCombobox();
    enableUI(false);
#if (QT_VERSION < QT_VERSION_CHECK(5, 15, 1))
    QDesktopWidget *desktop = QApplication::desktop();

    int screenWidth = desktop->screenGeometry().width();
    int screenHeight = desktop->screenGeometry().height();
#else
    QScreen *screen = QGuiApplication::primaryScreen();

    int screenWidth = screen->geometry().width();
    int screenHeight = screen->geometry().height();
#endif

    int x = screenWidth*0.1;
    int y = screenHeight*0.1;

    resize(screenWidth*0.8, screenHeight*0.8);
    move(x, y);

    if (ui->treeWidget->topLevelItemCount()>0){
        int index = 0;
        while (index<ui->treeWidget->topLevelItemCount()){
            if (ui->treeWidget->topLevelItem(index)->childCount()>0)
                ++index;
            else {
                report.loadFromFile(ui->treeWidget->topLevelItem(index)->data(0,Qt::UserRole).toString());
                ui->treeWidget->setCurrentItem(ui->treeWidget->topLevelItem(index));
                break;
            }
        }

    }
    m_preview->refreshPages();
}

LimReport::~LimReport()
{
    delete ui;
}

void LimReport::enableUI(bool value)
{
    ui->actionDesign_Report->setEnabled(value);
    ui->actionPrint_Report->setEnabled(value);
    ui->actionExport_to_PDF->setEnabled(value);
    ui->actionFirst_Page->setEnabled(value);
    ui->actionPrior_Page->setEnabled(value);
    ui->actionNext_Page->setEnabled(value);
    ui->actionLast_Page->setEnabled(value);
    ui->actionZoomIn->setEnabled(value);
    ui->actionZoom_Out->setEnabled(value);
    ui->actionFit_Width->setEnabled(value);
    ui->actionFit_Page->setEnabled(value);
    ui->actionOne_to_One->setEnabled(value);
    m_pageNavigator->setEnabled(value);
    m_scalePercent->setEnabled(value);
}

void LimReport::slotScalePercentChanged(int percent)
{
    //ui->cbScalePercent->setEditText(QString("%1%").arg(percent));
    m_scalePercent->setEditText(QString("%1%").arg(percent));
}

void LimReport::scaleComboboxChanged(QString text)
{
    m_preview->setScalePercent(text.remove(text.count()-1,1).toInt());
}

void LimReport::slotPagesSet(int pagesCount)
{
    //    ui->sbPageNavigator->setSuffix(tr(" of %1").arg(pagesCount));
    //    ui->sbPageNavigator->setMinimum(1);
    //    ui->sbPageNavigator->setMaximum(pagesCount);
    //    ui->sbPageNavigator->setValue(1);

    m_pageNavigator->setSuffix(tr(" of %1").arg(pagesCount));
    m_pageNavigator->setMinimum(1);
    m_pageNavigator->setMaximum(pagesCount);
    m_pageNavigator->setValue(1);
    enableUI(true);
}

void LimReport::slotPageChanged(int page)
{
    m_pageNavigator->setValue(page);
}

void LimReport::slotPageNavigatorChanged(int page)
{
    m_preview->pageNavigatorChanged(page);
}

void LimReport::on_treeWidget_itemClicked(QTreeWidgetItem *item, int )
{
    if (!report.isBusy()){
        report.loadFromFile(item->data(0,Qt::UserRole).toString());
        m_preview->refreshPages();
    }
}

void LimReport::initPercentCombobox()
{
    for (int i = 10; i<310; i+=10){
        //        ui->cbScalePercent->addItem(QString("%1%").arg(i));
        m_scalePercent->addItem(QString("%1%").arg(i));
    }
    //    ui->cbScalePercent->setCurrentIndex(4);
    m_scalePercent->setCurrentIndex(4);
}


void LimReport::slotDesignReport()
{
    report.designReport();
    m_preview->refreshPages();
}

void LimReport::slotOneToOne()
{
    m_preview->setScalePercent(100);
}

void LimReport::setData(Dialog_report::Set_report simpleData, QTableWidget* table_pic)
{

//    qDebug() << "LimReport::setData" << simpleData.testPressure;

    report.dataManager()->setReportVariable("description", simpleData.description);
    report.dataManager()->setReportVariable("prodCode", simpleData.prodCode);
    report.dataManager()->setReportVariable("serialNumber", simpleData.serialNumber);
    report.dataManager()->setReportVariable("testPressure", simpleData.testPressure);
    report.dataManager()->setReportVariable("testTemperature", simpleData.testTemperature);
    report.dataManager()->setReportVariable("information", simpleData.information);
    report.dataManager()->setReportVariable("timeStart", simpleData.timeStart);
    report.dataManager()->setReportVariable("timeEnd", simpleData.timeEnd);
    report.dataManager()->setReportVariable("meters", simpleData.meters);
    report.dataManager()->setReportVariable("testOperator", simpleData.testOperator);
    report.dataManager()->setReportVariable("testEngineer", simpleData.testEngineer);

    report.dataManager()->setReportVariable("timeDuration", simpleData.timeDuration);
    report.dataManager()->setReportVariable("chart_image_patch", simpleData.chart_image_patch);

    report.dataManager()->setReportVariable("pressure1Start", simpleData.pressure1Start);
    report.dataManager()->setReportVariable("pressure1End", simpleData.pressure1End);
    report.dataManager()->setReportVariable("pressure1Min", simpleData.pressure1Min);
    report.dataManager()->setReportVariable("pressure1Max", simpleData.pressure1Max);
    report.dataManager()->setReportVariable("pressure1StartTesting", simpleData.pressure1StartTesting);
    report.dataManager()->setReportVariable("pressure1EndTesting", simpleData.pressure1EndTesting);
    report.dataManager()->setReportVariable("pressure1DeltaTesting", simpleData.pressure1DeltaTesting);
    report.dataManager()->setReportVariable("unitLine", "бар");

    report.dataManager()->setReportVariable("pressure2Start", simpleData.pressure2Start);
    report.dataManager()->setReportVariable("pressure2End", simpleData.pressure2End);
    report.dataManager()->setReportVariable("pressure2Min", simpleData.pressure2Min);
    report.dataManager()->setReportVariable("pressure2Max", simpleData.pressure2Max);
    report.dataManager()->setReportVariable("pressure2StartTesting", simpleData.pressure2StartTesting);
    report.dataManager()->setReportVariable("pressure2EndTesting", simpleData.pressure2EndTesting);
    report.dataManager()->setReportVariable("pressure2DeltaTesting", simpleData.pressure2DeltaTesting);
    report.dataManager()->setReportVariable("unitLine", "бар");

    report.dataManager()->setReportVariable("pressure3Start", simpleData.pressure3Start);
    report.dataManager()->setReportVariable("pressure3End", simpleData.pressure3End);
    report.dataManager()->setReportVariable("pressure3Min", simpleData.pressure3Min);
    report.dataManager()->setReportVariable("pressure3Max", simpleData.pressure3Max);
    report.dataManager()->setReportVariable("pressure3StartTesting", simpleData.pressure3StartTesting);
    report.dataManager()->setReportVariable("pressure3EndTesting", simpleData.pressure3EndTesting);
    report.dataManager()->setReportVariable("pressure3DeltaTesting", simpleData.pressure3DeltaTesting);
    report.dataManager()->setReportVariable("unitLine", "бар");

    report.dataManager()->setReportVariable("timeStartTesting", simpleData.timeStartTesting);
    report.dataManager()->setReportVariable("timeEndTesting", simpleData.timeEndTesting);
    report.dataManager()->setReportVariable("timeDurationTesting", simpleData.timeDurationTesting);

    report.dataManager()->setReportVariable("tenzoStart", simpleData.tenzoStart);
    report.dataManager()->setReportVariable("tenzoEnd", simpleData.tenzoEnd);
    report.dataManager()->setReportVariable("tenzoMin", simpleData.tenzoMin);
    report.dataManager()->setReportVariable("tenzoMax", simpleData.tenzoMax);
    report.dataManager()->setReportVariable("unitLine", "кг");

    report.dataManager()->setReportVariable("temper1Start", simpleData.temper1Start);
    report.dataManager()->setReportVariable("temper1End", simpleData.temper1End);
    report.dataManager()->setReportVariable("temper1Min", simpleData.temper1Min);
    report.dataManager()->setReportVariable("temper1Max", simpleData.temper1Max);
    report.dataManager()->setReportVariable("temper1StartTesting", simpleData.temper1StartTesting);
    report.dataManager()->setReportVariable("temper1EndTesting", simpleData.temper1EndTesting);
    report.dataManager()->setReportVariable("temper1DeltaTesting", simpleData.temper1DeltaTesting);

    report.dataManager()->setReportVariable("temper2Start", simpleData.temper2Start);
    report.dataManager()->setReportVariable("temper2End", simpleData.temper2End);
    report.dataManager()->setReportVariable("temper2Min", simpleData.temper2Min);
    report.dataManager()->setReportVariable("temper2Max", simpleData.temper2Max);
    report.dataManager()->setReportVariable("temper2StartTesting", simpleData.temper2StartTesting);
    report.dataManager()->setReportVariable("temper2EndTesting", simpleData.temper2EndTesting);
    report.dataManager()->setReportVariable("temper2DeltaTesting", simpleData.temper2DeltaTesting);

    report.dataManager()->addModel("table_pic", table_pic->model(), false);
}
