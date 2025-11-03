#pragma once

#include <QWidget>
#include <fstream>
#include <istream>

#include "chart_stend.h"
#include "alarmwindow.h"
#include "QModbusDataUnit"
#include "dialog_report_stend.h"
#include "limreport.h"
#include "constants.h"


namespace Ui {
class Stend;
}

class Stend : public QWidget
{
    Q_OBJECT

public:
    explicit Stend(QWidget *parent = nullptr);
    ~Stend();

    void setOpenPort();
    void setClosePort();

    void updateDataStend(const QModbusDataUnit &unit);
    void updateDataStend(std::map<QDateTime, STEND_DATA> &data);

    void updateDataTenzo(int w);
    void updateDataTenzo(std::map<QDateTime, TENZO_DATA> &data)
    {
        swap(data, tenzo_data);
    }
    void updateDisplay();

    void settingPrint(std::map<QDateTime, STEND_DATA> &data, std::map<QDateTime, TENZO_DATA> &data_tenzo);
    void settingPrint(std::map<QDateTime, TENZO_DATA> &data_tenzo);
    std::map<QDateTime, STEND_DATA> getStendData();
    std::map<QDateTime, TENZO_DATA> getTenzoData();
    void clearChart();
    void setName(QString name);
    QString getNameChart();

    void resizeChartX(QDateTime time_start, QDateTime time_end);
    void clearData();
    double getTemperatureHeater();

    std::vector <std::vector<QString>>  get_label_legend()
    {
        return chart->get_label_legend();
    }

signals:
    void isAveraging(int arg);

private:
    // режимы работы
    enum MODE {
        VIEW,   //    наблюдение за данными датчиков
        TIMER,  //  работа таймера опрессовки
        TESTING, // проведения тестирования (опрессовка)
    };

    quint8 SERVER_ADDRESS = 16;
    const quint16 START_ADDRESS = 288;
    const quint16 AMOUNT = 15;
    const int TIME_WAIT_START = 30000; //   задержка перед стартом таймера паузы в режиме probe

    quint16  PERIOD = 100;

    quint64 t{};

    bool averaging = true; //флаг включения усреднения графика
    bool probe_pause = false; // флаг ручной паузы
    int counter_waiting_averag = 0; // счетчик пропусков данных для усреднения
    float mode = MODE::VIEW;
    const float Kaver = 0.1;

    std::map<QDateTime, STEND_DATA> stend_data{}; // время + данные стенда
    std::map<QDateTime, STEND_DATA> stend_data_for_print{}; // время + данные стенда для печати отчетов
    std::vector<STEND_DATA> v_stend_average_data = {}; // усредненные данные стенда
    STEND_DATA stend_average_data = {}; // усредненные данные стенда
    TENZO_DATA tenzo_average_data = {}; // усредненные данные тензо
    std::map<QDateTime, TENZO_DATA> tenzo_data{}; // время +  данные Тензо-М
    STEND_DATA max_volume_stend = {0.0, 0.0, 0.0, -40.0, -40.0};   //максимальное значение датчиков
    STEND_DATA min_volume_stend = {0.0, 0.0, 0.0, 200.0, 200.0};   //минимальное значение датчиков
    TENZO_DATA max_volume_tenzo = {0.0};
    TENZO_DATA min_volume_tenzo = {0.0};

    bool flag_end = false; // флаг последнего периода
    int remaining_timer_test_duration = 0;
    QDateTime timeStartTimer{};

    Ui::Stend *m_ui;
    Chart_stend *chart;

    QTimer *timer_test_chart;
    QTimer *timer_test_duration;
    QTimer *timer_tenzo_update;
    QTimer *timer_probe; // таймер обновления данных при работе по заданию
    QTimer *timer_wait_start; // таймер задержки пуска таймера тестирования при работе по таблице proba

    Alarmwindow *alarm_window = nullptr;

    Dialog_report *dialog_report = nullptr;
    LimReport *l = nullptr;
//        Job_test *probe = nullptr;


    QRandomGenerator generator;

    QString mbregistr_To_String(quint16 v0, quint16 v1);
    float mbregistr_To_float(quint16 v0, quint16 v1);
    void updateMax(STEND_DATA max_stend, TENZO_DATA max_tenzo);
    void updateMin(STEND_DATA max_stend, TENZO_DATA max_tenzo);

    void on_pushButton_Save_clicked();
    void on_pushButton_Load_clicked();

    void start_Timer(int period);
    void stop_Timer();
    void clear_data_display();
    void create_data_report(std::map<QDateTime, STEND_DATA> *log_data, std::map<QDateTime, TENZO_DATA> *log_data_tenzo);

    std::vector<std::vector<int>> table_to_vect(QTableWidget *tab);
    void initSlot();
    void resetAlarm();

    void pushStop(QDateTime time);
    void pushStart(QDateTime time);
    void startTesting(QDateTime time);
    void stopTesting(QDateTime time);


private slots:

    void slotTimerEndTest();

    void on_pushButton_Start_clicked();

    void press_ok_dialog_report();

    void on_checkBox_pr1_stateChanged(int arg1);
    void on_checkBox_pr2_stateChanged(int arg1);
    void on_checkBox_pr3_stateChanged(int arg1);
    void on_checkBox_t1_stateChanged(int arg1);
    void on_checkBox_t2_stateChanged(int arg1);

    void slotAveraging(int arg);
    void on_checkBox_weight_stateChanged(int arg1);

    void on_pushButton_reset_min_clicked();
    void on_pushButton_reset_max_clicked();
    void on_pushButton_startTimer_clicked();

    void on_pushButton_clicked();
};

