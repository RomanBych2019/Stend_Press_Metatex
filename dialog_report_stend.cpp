#include "dialog_report_stend.h"
#include "ui_dialog_report_stend.h"
#include <QDebug>
#include <QFileDialog>
#include <QSettings>


Dialog_report::Dialog_report(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Dialog_report_stend)
{
    ui->setupUi(this);
    setWindowTitle("Протокол испытания давление, температура и нагрузка");

    QStringList headers{"patch", "description"};
    ui->tableWidget_Pic->setColumnCount(2);
    ui->tableWidget_Pic->setShowGrid(true);
    ui->tableWidget_Pic->setHorizontalHeaderLabels(headers);
    ui->tableWidget_Pic->horizontalHeader()->setStretchLastSection(true);

    connect( this->ui->tableWidget_Pic, SIGNAL(cellChanged(int,int)),
             this->ui->tableWidget_Pic, SLOT(resizeRowsToContents()) );
    connect( this->ui->tableWidget_Pic->horizontalHeader(), SIGNAL(sectionResized(int,int,int)),
             this->ui->tableWidget_Pic, SLOT(resizeRowsToContents()) );

    QSettings users ("ini/user.ini", QSettings::IniFormat);
    users.setIniCodec("UTF-8");
    QString str = users.value("Operators").toString();
    QStringList strList = str.split('\n');
    ui->testOperator->addItems(strList);
    str = users.value("Engineers").toString();
    strList = str.split('\n');
    ui->testEngineer->addItems(strList);
}


void Dialog_report::set_prodCode(QString prodCode)
{
    auto n = prodCode.indexOf("_№");
    data_report.prodCode = prodCode;

    if (n < prodCode.size() && n >= 0)
    {
        data_report.prodCode.remove(n, prodCode.size());
        data_report.serialNumber = prodCode;
        data_report.serialNumber.remove(0, n+2);
        ui->serialNumber->setText(data_report.serialNumber);
    }
    ui->prodCode->setText(data_report.prodCode);
}


Dialog_report::~Dialog_report()
{
    delete ui;
}


QTableWidget* Dialog_report:: getTablePic()
{
    return ui->tableWidget_Pic;
}


void Dialog_report::on_buttonBox_accepted()
{
    data_report.description = ui->description->text();
    data_report.prodCode = ui->prodCode->text();
    data_report.serialNumber = ui->serialNumber->text();
    data_report.testOperator = ui->testOperator->currentText();
    data_report.testEngineer = ui->testEngineer->currentText();
    data_report.testPressure = ui->pressure->text().toInt();
    data_report.information = ui->info->toPlainText();
    data_report.testTemperature = ui->temperature->text().toInt();
    data_report.meters = ui->meters->text();
    emit press_ok();
}


void Dialog_report::on_clear_clicked()
{
    ui->description->clear();
    ui->serialNumber->clear();
    ui->temperature->clear();
    ui->pressure->clear();
    ui->weight->clear();
    ui->testOperator->setCurrentIndex(0);
    ui->testEngineer->setCurrentIndex(0);
    ui->info->clear();
    while (ui->tableWidget_Pic->rowCount())
        on_pushButton_dellPic_clicked();
}


void Dialog_report::on_pushButton_addPic_clicked()
{
    QString file_name = QFileDialog::getOpenFileName(this, "Выбрать картинку", "", " BMP JPG (*.bmp, *.jpg);; All files (*.*);");

    if (file_name.isNull()) {
        return;
    }

    ui->tableWidget_Pic->insertRow(ui->tableWidget_Pic->rowCount());
    ui->tableWidget_Pic->setItem(ui->tableWidget_Pic->rowCount()-1, 0, new QTableWidgetItem(file_name));
    ui->tableWidget_Pic->setItem(ui->tableWidget_Pic->rowCount()-1, 1, new QTableWidgetItem());
}


void Dialog_report::on_pushButton_dellPic_clicked()
{
    ui->tableWidget_Pic->removeRow(ui->tableWidget_Pic->rowCount()-1);
}


void Dialog_report::on_pushButton_load_2_clicked()
{
    QString file_name = QFileDialog::getOpenFileName(this, "Выбрать шаблон", "", " INI(*.ini);; All files (*.*);");

    if (file_name.isNull()) {
        return;
    }
    this->on_clear_clicked();

    //Чтение данный из файла
    QSettings settings (file_name, QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.beginGroup("Info");
    ui->description->setText(settings.value("description").toString());
    ui->prodCode->setText(settings.value("prodCode").toString());
    ui->serialNumber->setText(settings.value("serialNumber").toString());
    ui->info->setText(settings.value("info").toString());
    settings.endGroup();
    settings.beginGroup("Settings");
    ui->pressure->setText(settings.value("testPressure").toString());
    ui->temperature->setText(settings.value("testTemperature").toString());
    ui->weight->setText(settings.value("testWeight").toString());
    ui->meters->setText(settings.value("meters").toString());
    settings.endGroup();

    settings.beginGroup("Pic");
    QString patch = settings.value("picPatch").toString();
    QStringList lstPatch = patch.split('\n');
    QString picDescription = settings.value("picDescription").toString();
    QStringList lstPicDescription = picDescription.split('\n');
    settings.endGroup();

    for (auto i = 0; i < lstPatch.size(); i++)
    {
        if (!lstPatch.at(i).isEmpty())
        {
            ui->tableWidget_Pic->insertRow(ui->tableWidget_Pic->rowCount());
            ui->tableWidget_Pic->setItem(ui->tableWidget_Pic->rowCount()-1, 0, new QTableWidgetItem(lstPatch.at(i)));
            ui->tableWidget_Pic->setItem(ui->tableWidget_Pic->rowCount()-1, 1, new QTableWidgetItem(lstPicDescription.at(i)));
        }
    }
}


void Dialog_report::on_pushButton_save_2_clicked()
{
    QString file_name = QFileDialog::getSaveFileName(this, tr("Сохранить шаблон"), "", "INI(*.ini);;All Files (*.*)");
    //Запись в файл настроек
    QSettings settings(file_name, QSettings::IniFormat);
    settings.setIniCodec("UTF-8");

    settings.beginGroup("Info");
    settings.setValue("description", ui->description->text());
    settings.setValue("prodCode", ui->prodCode->text());
    settings.setValue("serialNumber", ui->serialNumber->text());
    settings.setValue("info", ui->info->toPlainText());
    settings.endGroup();

    settings.beginGroup("Settings");
    settings.setValue("testPressure", ui->pressure->text());
    settings.setValue("testTemperature", ui->temperature->text());
    settings.setValue("testWeight", ui->weight->text());
    settings.setValue("meters", ui->meters->text());
    settings.endGroup();

    settings.beginGroup("Pic");
    QString lstPatch{};
    QString lstPicDescription{};
    for (auto i = 0; i < ui->tableWidget_Pic->rowCount(); i++)
    {
        lstPatch +=ui->tableWidget_Pic->item(i, 1)->text() + "\n";
        lstPicDescription +=ui->tableWidget_Pic->item(i, 0)->text()+ "\n";
    }
    settings.setValue("picDescription", lstPatch);
    settings.setValue("picPatch", lstPicDescription);
    settings.endGroup();
}
