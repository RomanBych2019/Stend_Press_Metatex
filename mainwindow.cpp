#include "mainwindow.h"
//#include "alarmwindow.h"
#include "settingsdialog.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QLabel>
#include <QMessageBox>
#include <QModbusRtuSerialMaster>
#include <QStringList>
#include <QTimer>
#include <string.h>
#include <fcntl.h>
#include <QSqlRecord>
#include "constants.h"


using namespace std;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_serial_stend(new QSerialPort(this)),
      m_serial_tenzo(new QSerialPort(this)),
      m_serial_relay(new QSerialPort(this)),
      m_ui(new Ui::MainWindow),
      settingsPortDevises(new SettingsDialog),
      m_status(new QLabel)
{
    m_ui->setupUi(this);

    this->setWindowTitle(QDir::currentPath());

    dbQSql = QSqlDatabase::addDatabase("QSQLITE");

    setWindowTitle("Стенд опрессовки");

    timer_MBread_stend = new QTimer();
    timer_read_tenzo = new QTimer();
    controlStend = new Stend();
    m_ui->verticalLayout_stend->addWidget(controlStend);

    timer_display_update = new QTimer();
    timer_MBwrite_relay = new QTimer();
    controlRelay = new relay();
    m_ui->verticalLayout_relay->addWidget(controlRelay);

    timer_display_update->start(1000);
    m_ui->statusbar->addWidget(m_status);

    l = new LimReport;
    initActionsConnections();

//    m_ui->tabWidget->setTabVisible(1, false);

    date_selection = new Date_selection(nullptr);
    date_selection->setModal(true);
    date_selection->setWindowTitle("Выбор периода отчета");
}

MainWindow::~MainWindow() { delete m_ui; }

bool MainWindow::createQueryStend(QSqlDatabase &db, QDateTime timestamp, STEND_DATA &data) {

    db.close();
    db.setDatabaseName(DB_PATCH_STEND);
    if (!db.open()) {
        qDebug() << "База данных stend не открыта";
        statusBar()->showMessage(db.lastError().text(), 10000);
    }

    QString str;
    str = strF_Stend.arg(timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz"))
            .arg(QString::number(data.p1))
            .arg(QString::number(data.p2))
            .arg(QString::number(data.p3))
            .arg(QString::number(data.t1))
            .arg(QString::number(data.t2))
            .arg(QString::number(data.state));

    QSqlQuery *query = new QSqlQuery(db);

    if (query->exec(strTable_Stend))
        qDebug() << "В базе stend нет таблицы Stend_PT";

    if (!query->exec(str))
    {
        statusBar()->showMessage("Нельзя вставить запись в таблицу Stend_PT", 10000);
        return true;
    }
    return false;
}


/*  запрос данных Стенд (Modbus) */
void MainWindow::slotTimerReadMBStend() {
    connectMB(MBDeviceStend, m_serial_stend);

    if (MBDeviceStend->state() == QModbusDevice::ConnectedState) {
        readMBStend(START_ADDRESS_STEND, AMOUNT_STEND, MBDeviceStend);
    } else {
        statusBar()->showMessage(tr("Connect stend failed: ") + MBDeviceStend->errorString(), 10000);
    }
}

/* получение данных Стенд (Modbus)   */
void MainWindow::readMBStend(quint16 reg, qint16 size, QModbusClient *mbclient) {
    if (!mbclient)
        return;
    //    statusBar()->clearMessage();

    if (auto *lastRequest = mbclient->sendReadRequest(
                QModbusDataUnit(QModbusDataUnit::HoldingRegisters, reg, size),
                ADRESS_STEND)) {
        if (!lastRequest->isFinished())
        {
            connect(lastRequest, &QModbusReply::finished, this, &MainWindow::readReadyMBStend);
        }
        else
            delete lastRequest; // broadcast replies return immediately
    } else {

        statusBar()->showMessage(tr("Read stend error: ") + MBDeviceStend->errorString(), 10000);
    }
}

/*  обработка ответа Стенд (Modbus) */
void MainWindow::readReadyMBStend() {
    auto lastRequest = qobject_cast<QModbusReply *>(sender());
    data_from_stend = false;

    if (!lastRequest){
        return;
    }

    if (lastRequest->error() == QModbusDevice::NoError) {
        const QModbusDataUnit unit = lastRequest->result();
        controlStend->updateDataStend(unit);
        data_from_stend = true;

    } else if (lastRequest->error() == QModbusDevice::ProtocolError) {
        statusBar()->showMessage(
                    tr("Read response stend error: %1 (Mobus exception: 0x%2)")
                    .arg(lastRequest->errorString())
                    .arg(lastRequest->rawResult().exceptionCode(), -1, 16), 10000);
    } else {
        statusBar()->showMessage(tr("Read response stend error: %1 (code: 0x%2)")
                                 .arg(lastRequest->errorString()).arg(lastRequest->error(), -1, 16), 10000);
    }

    if (!controlStend->getStendData().empty())
    {
        auto it = controlStend->getStendData();
        auto i = it.end();
        i--;
        createQueryStend(dbQSql, i->first, i->second);

    }
    lastRequest->deleteLater();
}


bool MainWindow::createQueryTenzo(QSqlDatabase &db, QDateTime timestamp, TENZO_DATA &data)
{
    db.close();
    db.setDatabaseName(DB_PATCH_STEND);
    if (!db.open()) {
        qDebug() << "База данных stend не открыта";
        statusBar()->showMessage(db.lastError().text(), 10000);
    }

    QString str;
    str = strF_Tenzo.arg(timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz"))
            .arg(QString::number(data.w));

    QSqlQuery *query = new QSqlQuery(db);

    if (query->exec(strTable_Tenzo))
        qDebug() << "В базе stend нет таблицы Tenzo";

    if (!query->exec(str))
    {
        statusBar()->showMessage("Нельзя вставить запись в таблицу Tenzo", 10000);
        return true;
    }
    return false;
}

/*  запрос данных от Тензо датчика веса.
Полное описание протокола https://www.tenso-m.ru/pdf/Protocol_Tenso-M.pdf   */
void MainWindow::slotTimerReadTenzo() {

    QByteArray data{};
    data.push_back(0xff);
    data.push_back(0x10);
    data.push_back(0xc3);
    data.push_back(0xd0);
    data.push_back(0xff);
    data.push_back(0xff);

    if (m_serial_tenzo->isOpen()) {
        m_serial_tenzo->write(data, 6);
    } else {
        statusBar()->showMessage(tr("Port Tenzo closed"), 10000);
    }
}


void MainWindow::on_action_Stend_clear_triggered()
{
    controlStend->clearData();
}


void MainWindow::on_save_log_Stend_triggered()
{
    if (!dataStendToCSV.empty())
        exportDataToCSV(dataStendToCSV);
}

/*  обработка данных от Тензо датчика   */
void MainWindow::readReadyTenzo() {
    QByteArray data = m_serial_tenzo->readAll();

    if (data.size() == 10) {
        if (static_cast<uint8_t>(data[0]) == 0xff) {
            QString tmp{};
            tmp += QString("%1").arg((unsigned char)data[5], 2, 16, QChar('0'));
            tmp += QString("%1").arg((unsigned char)data[4], 2, 16, QChar('0'));
            tmp += QString("%1").arg((unsigned char)data[3], 2, 16, QChar('0'));
            int w = tmp.toInt();
            w *= data[6] & 0x80 ? -1 : 1;
            controlStend->updateDataTenzo(w);
            if (!controlStend->getTenzoData().empty())
            {
                auto it = controlStend->getTenzoData();
                auto i = it.end();
                i--;
                createQueryTenzo(dbQSql, i->first, i->second);
            }
        }

    }
}


void MainWindow::isAveragingStend(int i)
{
    i ? timer_display_update->start(1000) : timer_display_update->start(100);
}

/*  загрузка из сохраненной базы данных Stend и вывод графика по нему  */
void MainWindow::on_open_log_Stend_triggered()
{

    Date_selection::date dat{};

    date_selection->show();

    if (date_selection->exec() == QDialog::Accepted){
        dat = date_selection->getDateReport();
    }
    else
        return;
    QString patch = QDir::currentPath();

    dbQSql.setDatabaseName(DB_PATCH_STEND);

    if (!dbQSql.open()) {
        qDebug() << "База данных stend не открыта";
        qDebug() << patch + "/" + DB_PATCH_STEND + " : " + dbQSql.lastError().text();
        statusBar()->showMessage(dbQSql.lastError().text(), 10000);
        return;
    }

    QSqlQuery query =  QSqlQuery(dbQSql);

    QString sel_Stend = "SELECT DateTime, Давление1, Давление2, Давление3, Температура1, Температура2, State FROM Stend_PT WHERE DateTime BETWEEN '" + dat.begin + "' and '" + dat.end + "'";

    if (!query.exec(sel_Stend))
    {
        statusBar()->showMessage("Нельзя прочитать запись из таблицы Stend_PT", 10000);
    }

    std::map<QDateTime, STEND_DATA> stend_data{}; // время +  данные стенда
    while (query.next())
    {
        QDateTime time = query.value(0).toDateTime();
        STEND_DATA data{};
        data.p1 = query.value(1).toFloat();
        data.p2 = query.value(2).toFloat();
        data.p3 = query.value(3).toFloat();
        data.t1 = query.value(4).toFloat();
        data.t2 = query.value(5).toFloat();
        data.state = query.value(6).toInt();
        stend_data[time] = data;
    }

    dataStendToCSV.clear();
    dataStendToCSV = stend_data;
    controlStend->updateDataStend(stend_data);

    QString sel_Tenzo = "SELECT DateTime, Нагрузка FROM Tenzo WHERE DateTime BETWEEN '" + dat.begin + "' and '" + dat.end + "'";

    if (!query.exec(sel_Tenzo))
        statusBar()->showMessage("Нельзя прочитать запись из таблицы Tenzo", 10000);

    std::map<QDateTime, TENZO_DATA> tenzo_data{}; // время +  данные тензодатчика
    while (query.next())
    {
        QDateTime time = query.value(0).toDateTime();
        TENZO_DATA data{};
        data.w = query.value(1).toFloat();
        tenzo_data[time] = data;
    }

    dataTenzoToCSV.clear();
    dataTenzoToCSV = tenzo_data;
    controlStend->updateDataTenzo(tenzo_data);

    dbQSql.close();
    m_ui->tabWidget->setCurrentIndex(2);
}


void MainWindow::on_action_report_stend_triggered()
{
//    controlStend->settingPrint(dataStendToCSV, dataTenzoToCSV);
    controlStend->settingPrint(dataTenzoToCSV);
}


void MainWindow::on_save_log_Tenzo_triggered()
{
    if (!dataTenzoToCSV.empty())
        exportDataToCSV(dataTenzoToCSV);
}

/*  экспорт результата Stend в формат CSV  */
bool MainWindow::exportDataToCSV(std::map<QDateTime, STEND_DATA> data)  {

    QDateTime timestamp = data.begin()->first;
    QString name = timestamp.toString("dd.MM.yyyy_hh.mm");
    QString fileName{};

    name = "log/CSV/" + name + "_Stend_" + controlStend->getNameChart();
    fileName = QFileDialog::getSaveFileName(this, tr("Сохранить тест"), name, "CSV(*.csv);;All Files (*.*)");
    if (fileName.isNull()) {
        return false;
    }

    QString str = "Время час:мин:сек.мс\tP1, бар\tP2, бар\tP3, бар\tT1, °C\tT2, °C\n, State\n";

    std::ofstream output(fileName.toLocal8Bit().constData());
    output << str.toStdString();

    str.clear();
    for (const auto &[date, dat] : data) {
        str += date.toString(time_format::TIME_FORMAT_MSEC) + "\t";
        str += QString::number(dat.p1) + "\t" + QString::number(dat.p2) + "\t" + QString::number(dat.p3)
                + "\t" + QString::number(dat.t1) + "\t" + QString::number(dat.t2) + "\n" + QString::number(dat.state) + "\n";
    }
    output << str.toStdString();
    return true;
}

/*  экспорт результата Tenzo в формат CSV  */
bool MainWindow::exportDataToCSV(std::map<QDateTime, TENZO_DATA> data)  {

    QDateTime timestamp = data.begin()->first;
    QString name = timestamp.toString("dd.MM.yyyy_hh.mm");
    QString fileName{};

    name = "log/CSV/" + name + "_Tenzo_" + controlStend->getNameChart();
    fileName = QFileDialog::getSaveFileName(this, tr("Сохранить тест"), name, "CSV(*.csv);;All Files (*.*)");
    if (fileName.isNull()) {
        return false;
    }

    QString str = "Время час:мин:сек.мс\tНагрузка, кг\n";

    std::ofstream output(fileName.toLocal8Bit().constData());
    output << str.toStdString();

    str.clear();
    auto d_ = data.begin()->first.toSecsSinceEpoch();
    int averageW = 0;
    int counter = 0;

    for (const auto &[date, dat] : data) {
        // усреднение за 1 секунду
        if (d_ == date.toSecsSinceEpoch())
        {
            averageW += std::abs(dat.w);
            counter++;
        }
        else
        {
            str += date.toString(time_format::TIME_FORMAT_SEC) + "\t";
            if (counter)
                str += QString::number(averageW / counter) + "\n";
            else
                str += QString::number(averageW) + "\n";
            averageW = 0;
            counter = 0;
            d_++;
        }
    }
    output << str.toStdString();
    return true;
}

/*  импорт файла *.csv Stend и вывод графика по нему */
void MainWindow::on_import_csv_Stend_triggered()
{
        QString file_name;
        file_name = QFileDialog::getOpenFileName(this, "Выбрать тест", "log/CSV/", "CSV (*.csv);; All files (*.*);");

        if (file_name.isNull()) {
            statusBar()->showMessage(tr("Файл с данными не выбран"), 10000);
            return;
        }

        std::map<QDateTime, QVector<QString>> table = load_table_string(file_name, time_format::TIME_FORMAT_MSEC);

        if (table.empty()) {
            statusBar()->showMessage(tr("Невозможно загрузить таблицу"), 10000);
            return;
        }

        for (const auto &[date, vec_value] : table) {
            if (!date.isValid()) {
                statusBar()->showMessage(tr("Неверные даты в загруженной таблице"), 10000);
                return;
            }
        }

        std::map<QDateTime, STEND_DATA> stend_data{}; // время +  данные стенда
        for (auto [time, dat] : table)
        {
            STEND_DATA data{};
            data.p1 = dat.at(0).toFloat();
            data.p2 = dat.at(1).toFloat();
            data.p3 = dat.at(2).toFloat();
            data.t1 = dat.at(3).toFloat();
            data.t2 = dat.at(4).toFloat();
            data.state = dat.at(5).toInt();
            stend_data[time] = data;
        }

        dataStendToCSV.clear();
        swap(stend_data, dataStendToCSV);
        controlStend->updateDataStend(dataStendToCSV);
}

/*  импорт файла *.csv Tenzo и вывод графика по нему */
void MainWindow::on_import_csv_Tenzo_triggered()
{
    QString file_name;
    file_name = QFileDialog::getOpenFileName(this, "Выбрать тест", "log/CSV/", "CSV (*.csv);; All files (*.*);");

    if (file_name.isNull()) {
        statusBar()->showMessage(tr("Файл с данными не выбран"), 10000);
        return;
    }

    std::map<QDateTime, QVector<QString>> table = load_table_string(file_name, time_format::TIME_FORMAT_MSEC);

    if (table.empty()) {
        statusBar()->showMessage(tr("Невозможно загрузить таблицу"), 10000);
        return;
    }

    for (const auto &[date, vec_value] : table) {
        if (!date.isValid()) {
            statusBar()->showMessage(tr("Неверные даты в загруженной таблице"), 10000);
            return;
        }
    }

    std::map<QDateTime, TENZO_DATA> tenzo_data{}; // время +  данные стенда
    for (auto [time, dat] : table)
    {
        TENZO_DATA data{};
        data.w = dat.at(0).toFloat();
        tenzo_data[time] = data;
    }

    dataStendToCSV.clear();
    controlStend->updateDataTenzo(tenzo_data);
}


void MainWindow::about() {
    QMessageBox::about(this, tr("Стенд опрессовки"), tr(""));
}

/*  обновление данных на экране */
void MainWindow::slotTimerDisplayUpdate()
{
    controlStend->updateDisplay();
}


void MainWindow::openSerialPorts() {
    const SettingsDialog::Settings p = settingsPortDevises->settings();
    m_serial_stend->setPortName(p.serialPortStend);
    m_serial_stend->setBaudRate(p.baudRate);
    m_serial_stend->setDataBits(p.dataBits);
    m_serial_stend->setParity(p.parity);
    m_serial_stend->setStopBits(p.stopBits);
    m_serial_stend->setFlowControl(p.flowControl);

    if (p.serialPortStend != "Not connected") {
        m_serial_stend->open(QIODevice::ReadWrite);
        timer_MBread_stend->start(p.period);
        controlStend->setOpenPort();
        MBDeviceStend = new QModbusRtuSerialMaster(this);
        connect(MBDeviceStend, &QModbusClient::errorOccurred, [this](QModbusDevice::Error) {statusBar()->showMessage(MBDeviceStend->errorString(), 10000);});
    }
    m_serial_tenzo->setPortName(p.serialPortTenzo);
    m_serial_tenzo->setBaudRate(p.baudRate);
    m_serial_tenzo->setDataBits(p.dataBits);
    m_serial_tenzo->setParity(p.parity);
    m_serial_tenzo->setStopBits(p.stopBits);
    m_serial_tenzo->setFlowControl(p.flowControl);
    if (p.serialPortTenzo != "Not connected") {
        m_serial_tenzo->open(QIODevice::ReadWrite);
        timer_read_tenzo->start(p.period);
        controlStend->setOpenPort();
    }

    m_serial_relay->setPortName(p.serialPortRelay);
    m_serial_relay->setBaudRate(p.baudRate);
    m_serial_relay->setDataBits(p.dataBits);
    m_serial_relay->setParity(p.parity);
    m_serial_relay->setStopBits(p.stopBits);
    m_serial_relay->setFlowControl(p.flowControl);
    if (p.serialPortRelay != "Not connected") {
        m_serial_relay->open(QIODevice::ReadWrite);
        timer_MBwrite_relay->start(1000);
        MBDeviceRelay = new QModbusRtuSerialMaster(this);
        connect(MBDeviceRelay, &QModbusClient::errorOccurred, [this](QModbusDevice::Error) {statusBar()->showMessage(MBDeviceRelay->errorString(), 10000);});
        m_ui->tabWidget->setTabVisible(3, true);
    }
    else
    {
        m_ui->tabWidget->setTabVisible(3, false);
    }

    m_ui->action_connect->setEnabled(false);
    m_ui->action_disconnect->setEnabled(true);
    m_ui->action_set_mb110->setEnabled(false);
}


void MainWindow::closeSerialPorts() {
    if (m_serial_stend != nullptr && m_serial_stend->isOpen())
        m_serial_stend->close();
    if (m_serial_tenzo != nullptr && m_serial_tenzo->isOpen())
        m_serial_tenzo->close();

    m_ui->action_connect->setEnabled(true);
    m_ui->action_disconnect->setEnabled(false);
    m_ui->action_set_mb110->setEnabled(true);

    statusBar()->showMessage(tr("Disconnected"));

    timer_MBread_stend->stop();
    timer_read_tenzo->stop();

    delete MBDeviceStend;
    MBDeviceStend = nullptr;

    delete MBDeviceRelay;
    MBDeviceRelay = nullptr;

    controlStend->setClosePort();
}


void MainWindow::connectMB(QModbusClient *mbclient, QSerialPort *port) {
    if (!mbclient)
        return;

    if (port->isOpen())
        port->close();

    if (mbclient->state() != QModbusDevice::ConnectedState) {
        mbclient->setConnectionParameter(QModbusDevice::SerialPortNameParameter, port->portName());
        mbclient->setConnectionParameter(QModbusDevice::SerialParityParameter, port->parity());
        mbclient->setConnectionParameter(QModbusDevice::SerialBaudRateParameter, port->baudRate());
        mbclient->setConnectionParameter(QModbusDevice::SerialDataBitsParameter, port->dataBits());
        mbclient->setConnectionParameter(QModbusDevice::SerialStopBitsParameter, port->stopBits());
        mbclient->setTimeout(200);
        mbclient->setNumberOfRetries(1);

        if (!mbclient->connectDevice()) {
            statusBar()->showMessage(tr("Connect failed: ") + mbclient->errorString(), 10000);
        }
    }
}


float MainWindow::mbregistr_To_float(quint16 v0, quint16 v1) {
    quint16 valBuf[2] = {v1, v0};
    float res = *(float *)valBuf;
    return res;
}


void MainWindow::initActionsConnections() {
    connect(m_ui->action_connect, &QAction::triggered, this, &MainWindow::openSerialPorts);
    connect(m_ui->action_disconnect, &QAction::triggered, this, &MainWindow::closeSerialPorts);
    connect(m_ui->action_set_mb110, &QAction::triggered, settingsPortDevises, &SettingsDialog::show);

    connect(timer_MBread_stend, SIGNAL(timeout()), this, SLOT(slotTimerReadMBStend()));
    connect(timer_read_tenzo, SIGNAL(timeout()), this, SLOT(slotTimerReadTenzo()));
    connect(m_serial_tenzo, SIGNAL(readyRead()), this, SLOT(readReadyTenzo()));
    connect(controlStend, SIGNAL(isAveraging(int)), this, SLOT(isAveragingStend(int)));

    connect(timer_MBwrite_relay, SIGNAL(timeout()), this, SLOT(slotTimerWriteRelay()));
    connect(timer_display_update, SIGNAL(timeout()), this, SLOT(slotTimerDisplayUpdate()));
}

/*  парсинг загруженой таблицы String *.csv  */
std::map<QDateTime, QVector<QString>> MainWindow::load_table_string(QString &name, const QString &timeformat) {

    std::map<QDateTime, QVector<QString>> tabl;
    QString tmp_str{};
    bool flag_date = true;
    QDateTime tmp_date{};
    const int MAX = 1024;
    char buf[MAX]{};
    char buf1[MAX]{};

    std::ifstream  input(name.toLocal8Bit().constData());

    input.getline(buf1, MAX);

    while (!input.eof())
    {
        input.getline(buf, MAX);
        for (int i = 0; i < MAX; i++) {
            if ((buf[i] == '\t' || buf[i] == ';') && flag_date) {
                tmp_date = QDateTime::fromString(tmp_str, timeformat);
                flag_date = false;
                tmp_str = "";
            } else if (buf[i] == '\u0000' || buf[i] == '\t' || buf[i] == ';') {
                tabl[tmp_date].push_back(QString::fromUtf8(tmp_str.toLatin1().constData()));
                tmp_str = "";
                if (buf[i] == '\u0000') {
                    flag_date = true;
                }
            } else {
                tmp_str += buf[i];
            }

            if (!buf[i])
                break;
        }
    }
    return tabl;
}


void MainWindow::on_action_report_template_triggered()
{
    l->show();
}


void MainWindow::slotTimerWriteRelay()
{
    if (MBDeviceStend != nullptr)
    {
        if (data_from_stend)
            controlRelay->update_heater(controlStend->getTemperatureHeater());
        else
            controlRelay->update_heater(0);
    }
    else
        controlRelay->update_heater(0);
    connectMB(MBDeviceRelay, m_serial_relay);

    if (MBDeviceRelay->state() == QModbusDevice::ConnectedState)
        readMBRelay(START_ADDRESS_RELAY, AMOUNT_RELAY, MBDeviceRelay);
     else
        statusBar()->showMessage(tr("Connect relay failed: ") + MBDeviceStend->errorString(), 10000);
}


/* получение данных Реле (Modbus)   */
void MainWindow::readMBRelay(quint16 reg, qint16 size, QModbusClient *mbclient) {
    if (!mbclient)
        return;

    if (auto *lastRequest = mbclient->sendReadRequest(QModbusDataUnit(QModbusDataUnit::HoldingRegisters, reg, size), ADRESS_RELAY))
    {
        if (!lastRequest->isFinished())
            connect(lastRequest, &QModbusReply::finished, this, &MainWindow::readReadyMBRelay);
        else
            delete lastRequest; // broadcast replies return immediately
    } else
        statusBar()->showMessage(tr("Read relay error: ") + MBDeviceStend->errorString(), 10000);
}

/*  обработка ответа реле (Modbus) */
void MainWindow::readReadyMBRelay() {
    auto lastRequest = qobject_cast<QModbusReply *>(sender());
    data_from_stend = false;

    if (!lastRequest){
        return;
    }

    if (lastRequest->error() == QModbusDevice::NoError) {
        const QModbusDataUnit unit = lastRequest->result();
        controlRelay->updateData(unit);
        data_from_stend = true;

    } else if (lastRequest->error() == QModbusDevice::ProtocolError) {
        statusBar()->showMessage(
                    tr("Read response stend error: %1 (Mobus exception: 0x%2)")
                    .arg(lastRequest->errorString())
                    .arg(lastRequest->rawResult().exceptionCode(), -1, 16), 10000);
    } else
        statusBar()->showMessage(tr("Read response stend error: %1 (code: 0x%2)").arg(lastRequest->errorString()).arg(lastRequest->error(), -1, 16), 10000);

    lastRequest->deleteLater();

    QVector<quint16> d{};
    d.push_back(controlRelay->get_relay());
    MBDeviceRelay->sendWriteRequest(QModbusDataUnit(QModbusDataUnit::HoldingRegisters, START_ADDRESS_RELAY, d), ADRESS_RELAY);
}
