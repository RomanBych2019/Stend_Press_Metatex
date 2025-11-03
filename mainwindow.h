#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QLabel>
#include <QMainWindow>
#include <QSerialPort>
#include <QModbusDataUnit>
#include <QTcpSocket>
#include <QModbusTcpClient>
#include <fstream>
#include <istream>
#include <iostream>
#include <map>
#include <deque>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QDir>
#include <QSqlError>
#include "date_selection.h"
#include "settingsdialog.h"
#include "limreport.h"

#include "stend.h"
#include "relay.h"

QT_BEGIN_NAMESPACE

class QModbusClient;
class QModbusReply;

namespace Ui {
class MainWindow;
class SettingsDialog;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:

    //   расчет контрольной суммы Modbus
    uint16_t crc(uint8_t *data, uint8_t size)
    {
        uint16_t pos;
        uint16_t crc = 0xFFFF;

        for (pos = 0; pos < size; pos++)
        {
            crc ^= (uint16_t)data[pos];
            for (uint8_t i = 8; i != 0; i--)
            {
                if ((crc & 0x0001) != 0)
                {
                    crc >>= 1;
                    crc ^= 0xA001;
                }
                else
                    crc >>= 1;
            }
        }
        return crc;
    }

    const quint8 ADRESS_RELAY = 29;
    const quint16 START_ADDRESS_RELAY = 50;
    const quint16 AMOUNT_RELAY = 1;

    const quint8 ADRESS_STEND = 16;
    const quint16 START_ADDRESS_STEND = 288;
    const quint16 AMOUNT_STEND = 15;

//    const QString MB_TCP_PORT = "502";
    quint8 command_mb[11];

    QSerialPort *m_serial_stend = nullptr;
    QSerialPort *m_serial_tenzo = nullptr;
    QSerialPort *m_serial_relay = nullptr;

    QSqlDatabase dbQSql;
    const QString DB_PATCH_STEND = "dbQSql/stend.db";

    QString strTable_Stend = "CREATE TABLE Stend_PT(DateTime DATETIME, Давление1 INT, Давление2 INT, Давление3 INT, Температура1 INT, Температура2 INT, State INT)";
    QString strF_Stend = "INSERT INTO Stend_PT(DateTime, Давление1, Давление2, Давление3, Температура1, Температура2, State)"
                         "VALUES ('%1', '%2', '%3', '%4', '%5', '%6', '%7')";
    QString strTable_Tenzo = "CREATE TABLE Tenzo(DateTime DATETIME, Нагрузка INT)";
    QString strF_Tenzo = "INSERT INTO Tenzo(DateTime, Нагрузка)"
                         "VALUES ('%1', '%2')";
    bool createQueryStend(QSqlDatabase &db, QDateTime timestamp, STEND_DATA &data);
    bool createQueryTenzo(QSqlDatabase &db, QDateTime timestamp, TENZO_DATA &data);

    Stend *controlStend;

    QModbusClient *MBDeviceStend = nullptr;

    bool exportDataToCSV(std::map<QDateTime, STEND_DATA> data);
    bool exportDataToCSV(std::map<QDateTime, TENZO_DATA> data);

    QTimer *timer_MBread_stend;
    QTimer *timer_read_tenzo;
    QTimer *timer_MBwrite_relay;

    bool data_from_stend = false;
    std::map<QDateTime, STEND_DATA> dataStendToCSV{};
    std::map<QDateTime, TENZO_DATA> dataTenzoToCSV{};

    float mbregistr_To_float(quint16 v0, quint16 v1);

    relay *controlRelay;
    QModbusClient *MBDeviceRelay = nullptr;

    Ui::MainWindow *m_ui = nullptr;
    SettingsDialog *settingsPortDevises = nullptr;
    QLabel *m_status = nullptr;

    LimReport *l = nullptr;

    QModbusDataUnit readRequest() const;
    QModbusDataUnit writeRequest() const;
    QModbusClient *modbusWB = nullptr;

    Date_selection *date_selection = nullptr;

    QTimer *timer_saveQSql;
    QTimer *timer_display_update;

    void initActionsConnections();
    void connectMB(QModbusClient *mbclient, QSerialPort *port);
    void write(quint8 layer, quint16 start_reg, const QVector<quint16> &data, QModbusClient *modbus_devise);

    std::map<QDateTime, QVector<QString>> load_table_string(QString &name, const QString &timeformat);

private slots:

    void openSerialPorts();
    void closeSerialPorts();
    void slotTimerDisplayUpdate();

    void slotTimerWriteRelay();
    void readReadyMBRelay();
    void readMBRelay(quint16 reg, qint16 size, QModbusClient *mbclient);

    void isAveragingStend(int i);
    void slotTimerReadMBStend();
    void slotTimerReadTenzo();
    void readMBStend(quint16 reg, qint16 size, QModbusClient *mbclient);
    void readReadyMBStend();
    void readReadyTenzo();
    void on_action_report_stend_triggered();
    void on_open_log_Stend_triggered();
    void on_action_Stend_clear_triggered();
    void on_save_log_Stend_triggered();
    void on_save_log_Tenzo_triggered();
    void about();
    void on_action_report_template_triggered();
    void on_import_csv_Stend_triggered();
    void on_import_csv_Tenzo_triggered();
};
#endif // MAINWINDOW_H
