#include "QModbusDataUnit"
#include "stend.h"
#include "ui_stend.h"

Stend::Stend(QWidget *parent) :
    QWidget(parent),
    m_ui(new Ui::Stend)
{
    m_ui->setupUi(this);

    chart = new Chart_stend();
    m_ui->verticalLayout_chart->addWidget(chart);

    dialog_report = new Dialog_report(nullptr);

    setClosePort();

    m_ui->label_Pressure_1->setVisible(m_ui->checkBox_pr1->checkState());
    m_ui->label_max_pres1->setVisible(m_ui->checkBox_pr1->isChecked());
    m_ui->label_min_pres1->setVisible(m_ui->checkBox_pr1->isChecked());

    m_ui->label_Pressure_2->setVisible(m_ui->checkBox_pr2->checkState());
    m_ui->label_max_pres2->setVisible(m_ui->checkBox_pr2->isChecked());
    m_ui->label_min_pres2->setVisible(m_ui->checkBox_pr2->isChecked());

    m_ui->label_Pressure_3->setVisible(m_ui->checkBox_pr3->checkState());
    m_ui->label_max_pres3->setVisible(m_ui->checkBox_pr3->isChecked());
    m_ui->label_min_pres3->setVisible(m_ui->checkBox_pr3->isChecked());

    m_ui->label_Temperature_1->setVisible(m_ui->checkBox_t1->checkState());
    m_ui->label_max_temper1->setVisible(m_ui->checkBox_t1->isChecked());
    m_ui->label_min_temper1->setVisible(m_ui->checkBox_t1->isChecked());

    m_ui->label_Temperature_2->setVisible(m_ui->checkBox_t2->checkState());
    m_ui->label_max_temper2->setVisible(m_ui->checkBox_t2->isChecked());
    m_ui->label_min_temper2->setVisible(m_ui->checkBox_t2->isChecked());

    m_ui->label_weight->setVisible(m_ui->checkBox_weight->checkState());
    m_ui->label_max_weight->setVisible(m_ui->checkBox_weight->isChecked());
    m_ui->label_min_weight->setVisible(m_ui->checkBox_weight->isChecked());

    l = new LimReport;

    {
        timer_test_duration = new QTimer();
        timer_wait_start = new QTimer();
        timer_probe = new QTimer();

#ifdef TEST
        timer_test_chart = new QTimer();
        timer_test_chart->start(500);
#endif
    }


    QStringList headers{"Δt, мин", "ΔP1, бар", "ΔP2, бар", "ΔPг, бар"};
    m_ui->tableWidget_Result->setColumnCount(4);
    m_ui->tableWidget_Result->setShowGrid(true);
    m_ui->tableWidget_Result->setColumnWidth(0, 70);
    m_ui->tableWidget_Result->setColumnWidth(1, 80);
    m_ui->tableWidget_Result->setColumnWidth(2, 80);
    m_ui->tableWidget_Result->setColumnWidth(3, 80);
    m_ui->tableWidget_Result->horizontalHeader()->setStretchLastSection(true);
    m_ui->tableWidget_Result->setHorizontalHeaderLabels(headers);
    m_ui->tableWidget_Result->setEditTriggers(QAbstractItemView::NoEditTriggers);

    initSlot();

}

Stend::~Stend()
{
    delete m_ui;
}

void Stend::setOpenPort()
{
    m_ui->pushButton_Start->setEnabled(true);
}

void Stend::setClosePort()
{
    m_ui->pushButton_Start->setEnabled(false);
    m_ui->pushButton_Start->setStyleSheet("background-color:; color:");
}

void Stend::initSlot()
{
    connect(timer_test_duration, SIGNAL(timeout()), this, SLOT(slotTimerEndTest()));
    connect(chart, SIGNAL(isAveraging(int)), this, SLOT(slotAveraging(int)));
    //    connect(timer_probe, SIGNAL(timeout()), this, SLOT(slotTimerProbe()));
    //    connect(timer_wait_start, SIGNAL(timeout()), this, SLOT(slotTimerWaitStart()));
}

//   обновление данных на экране
void Stend::updateDisplay()
{
    // данные от стенда
    if (!stend_data.empty()) {

        for (auto [t, data] : stend_data)
        {
            // вычисление среднего
            if (averaging && counter_waiting_averag > 5) // включен флаг усреднения
            {
                stend_average_data.p1 = stend_average_data.p1 * (1 - Kaver) + data.p1 * Kaver;
                stend_average_data.p2 = stend_average_data.p2 * (1 - Kaver) + data.p2 * Kaver;
                stend_average_data.p3 = stend_average_data.p3 * (1 - Kaver) + data.p3 * Kaver;
                stend_average_data.t1 = stend_average_data.t1 * (1 - Kaver) + data.t1 * Kaver;
                stend_average_data.t2 = stend_average_data.t2 * (1 - Kaver) + data.t2 * Kaver;
            }
            else
            {
                stend_average_data.p1 = data.p1;
                stend_average_data.p2 = data.p2;
                stend_average_data.p3 = data.p3;
                stend_average_data.t1 = data.t1;
                stend_average_data.t2 = data.t2;
            }

            if (m_ui->groupBox_P1->isEnabled())
                m_ui->label_Pressure_1->setText(QString::number(stend_average_data.p1, 'f', 1));
            else
                m_ui->label_Pressure_1->setText("");

            if (m_ui->groupBox_P2->isEnabled())
                m_ui->label_Pressure_2->setText(QString::number(stend_average_data.p2, 'f', 1));
            else
                m_ui->label_Pressure_2->setText("");

            if (m_ui->groupBox_P3->isEnabled())
                m_ui->label_Pressure_3->setText(QString::number(stend_average_data.p3, 'f', 1));
            else
                m_ui->label_Pressure_3->setText("");

            if (m_ui->groupBox_T1->isEnabled())
                m_ui->label_Temperature_1->setText(QString::number(stend_average_data.t1, 'f', 0));
            else
                m_ui->label_Temperature_1->setText("");

            if (m_ui->groupBox_T2->isEnabled())
                m_ui->label_Temperature_2->setText(QString::number(stend_average_data.t2, 'f', 0));
            else
                m_ui->label_Temperature_2->setText("");

            // определение максимального значения во время теста
            max_volume_stend.p1 = std::max(max_volume_stend.p1, stend_average_data.p1);
            max_volume_stend.p2 = std::max(max_volume_stend.p2, stend_average_data.p2);
            max_volume_stend.p3 = std::max(max_volume_stend.p3, stend_average_data.p3);
            max_volume_stend.t1 = std::max(max_volume_stend.t1, stend_average_data.t1);
            max_volume_stend.t2 = std::max(max_volume_stend.t2, stend_average_data.t2);

            // определение минимального значения во время теста
            min_volume_stend.p1 = std::min(min_volume_stend.p1, stend_average_data.p1);
            min_volume_stend.p2 = std::min(min_volume_stend.p2, stend_average_data.p2);
            min_volume_stend.p3 = std::min(min_volume_stend.p3, stend_average_data.p3);
            min_volume_stend.t1 = std::min(min_volume_stend.t1, stend_average_data.t1);
            min_volume_stend.t2 = std::min(min_volume_stend.t2, stend_average_data.t2);

            if ((data.state == 1) && !chart->getStateTimer())
            {
                this->startTesting(t);
            }
            if ((data.state == 0) && chart->getStateTimer())
            {
                this->stopTesting(t);
            }
            chart->updateStend({stend_average_data.p1, stend_average_data.p2, stend_average_data.p3, stend_average_data.t1, stend_average_data.t2}, t);
        }
        counter_waiting_averag++;
    }

    // Данные от Тензо-М
    if (!tenzo_data.empty()) {
        for (auto [t, data] : tenzo_data)
        {
            if (averaging) // включен флаг усреднения
            {
                tenzo_average_data.w = tenzo_average_data.w * (1 - Kaver) + data.w * Kaver;
            }
            else
            {
                tenzo_average_data.w = data.w;
            }

            if (m_ui->groupBox_weight->isEnabled()) {
                m_ui->label_weight->setText(QString::number(tenzo_average_data.w, 'f', 0));
            } else
                m_ui->label_weight->setText("");

            max_volume_tenzo.w = std::max(max_volume_tenzo.w, tenzo_average_data.w);
            min_volume_tenzo.w = std::min(min_volume_tenzo.w, tenzo_average_data.w);

            chart->updateTenzo({tenzo_average_data.w}, t);
        }
    }

    // обновление данных максимумов на дисплее
    updateMax(max_volume_stend, max_volume_tenzo);
    // обновление данных минимумов на дисплее
    updateMin(min_volume_stend, min_volume_tenzo);

    QDateTime timestamp = QDateTime::currentDateTime();
    QDateTime timestart = QDateTime::fromString(m_ui->label_time_start->text(), time_format::TIME_FORMAT_MSEC);
    if (timestamp.isValid() && timestart.isValid()) {
        QDateTime interval = QDateTime::fromMSecsSinceEpoch(timestamp.toMSecsSinceEpoch() - timestart.toMSecsSinceEpoch());
        interval = interval.addSecs(-3600 * 3);
    }

    // обновление обратного отсчета таймера
    if (timer_test_duration->isActive()) {
        m_ui->label_timer_end->setText(QDateTime::fromMSecsSinceEpoch(timer_test_duration->remainingTime()).toString("mm:ss"));
    }

    tenzo_data.clear();
    stend_data.clear();

}


void Stend::resizeChartX(QDateTime time_start, QDateTime time_end)
{
    chart->resizeX(time_start, time_end);
}


void Stend::settingPrint(std::map<QDateTime, STEND_DATA> &data, std::map<QDateTime, TENZO_DATA> &data_tenzo)
{
    dialog_report->setModal(true);
    dialog_report->set_prodCode(chart->getName());
    dialog_report->show();
    create_data_report(&data, &data_tenzo);
    connect(dialog_report, SIGNAL(press_ok()), this, SLOT(press_ok_dialog_report()));
}

void Stend::settingPrint(std::map<QDateTime, TENZO_DATA> &data_tenzo)
{
    dialog_report->setModal(true);
    dialog_report->set_prodCode(chart->getName());
    dialog_report->show();
    create_data_report(&stend_data_for_print, &data_tenzo);
    connect(dialog_report, SIGNAL(press_ok()), this, SLOT(press_ok_dialog_report()));
}


QString Stend::getNameChart()
{
    return chart->getName();
}


std::map<QDateTime, STEND_DATA> Stend::getStendData()
{
    return stend_data;
}


std::map<QDateTime, TENZO_DATA> Stend::getTenzoData()
{
    return tenzo_data;
}


void Stend::clearChart()
{
    chart->clear();
}


void Stend::setName(QString name)
{
    chart->setName(name);
}


void Stend::updateDataStend(const QModbusDataUnit &unit)
{
    QDateTime timestamp = QDateTime::currentDateTime();

    int state = 0;
    if (mode == VIEW)
        state = 0;
    if (mode == TESTING)
        state = 1;
    stend_data[timestamp] = {mbregistr_To_float(unit.value(0), unit.value(1)),
                             mbregistr_To_float(unit.value(3), unit.value(4)),
                             mbregistr_To_float(unit.value(6), unit.value(7)),
                             mbregistr_To_float(unit.value(9), unit.value(10)),
                             mbregistr_To_float(unit.value(12), unit.value(13)),
                             state};
    stend_data_for_print[timestamp] = {mbregistr_To_float(unit.value(0), unit.value(1)),
                                       mbregistr_To_float(unit.value(3), unit.value(4)),
                                       mbregistr_To_float(unit.value(6), unit.value(7)),
                                       mbregistr_To_float(unit.value(9), unit.value(10)),
                                       mbregistr_To_float(unit.value(12), unit.value(13)),
                                       state};
}


void Stend::updateDataStend(std::map<QDateTime, STEND_DATA> &data)
{
    stend_data_for_print.clear();
    min_volume_stend.p1 = data.begin()->second.p1;
    min_volume_stend.p2 = data.begin()->second.p2;
    min_volume_stend.p3 = data.begin()->second.p3;
    min_volume_stend.t1 = data.begin()->second.t1;
    min_volume_stend.t2 = data.begin()->second.t2;
    for (auto d : data)
        stend_data_for_print.insert(d);
    swap(data, stend_data);
}


void Stend::updateDataTenzo(int w)
{
    QDateTime timestamp = QDateTime::currentDateTime();
    tenzo_data[timestamp] = {static_cast<float>(w)};
}


QString Stend::mbregistr_To_String(quint16 v0, quint16 v1) {
    quint16 valBuf[2] = {v1, v0};
    float res = *(float *)valBuf;
    return QString::number(res, 'f', 1);
}


float Stend::mbregistr_To_float(quint16 v0, quint16 v1) {
    quint16 valBuf[2] = {v1, v0};
    float res = *(float *)valBuf;
    return res;
}


void Stend::on_pushButton_Start_clicked() {
    if (m_ui->pushButton_Start->text() == "СТАРТ")
        pushStart(QDateTime::currentDateTime());
    else
        pushStop(QDateTime::currentDateTime());
}


void Stend::pushStart(QDateTime time) {

    //    // Установка времени начала тестирирования
    //    QDateTime timestamp = QDateTime::currentDateTime();
    m_ui->label_time_start->setText(time.toString(time_format::TIME_FORMAT_SEC));
    m_ui->label_time_end->setText("...");

    QFont font = m_ui->pushButton_Start->font();
    font.setBold(true);
    m_ui->pushButton_Start->setFont(font);
    m_ui->pushButton_Start->setText("СТОП");
    mode = TESTING;
    //        this->on_pushButton_reset_min_clicked();
    //        this->on_pushButton_reset_max_clicked();
}

void Stend::startTesting(QDateTime time) {

    timeStartTimer = time;

    chart->timerStart(time, "Испытание");

    if (m_ui->checkBox_pr1->isChecked())
        dialog_report->data_report.pressure1StartTesting = m_ui->label_Pressure_1->text().toFloat() * 10;
    if (m_ui->checkBox_pr2->isChecked())
        dialog_report->data_report.pressure2StartTesting = m_ui->label_Pressure_2->text().toFloat() * 10;
    if (m_ui->checkBox_pr3->isChecked())
        dialog_report->data_report.pressure3StartTesting = m_ui->label_Pressure_3->text().toFloat() * 10;
    if (m_ui->checkBox_t1->isChecked())
        dialog_report->data_report.temper1StartTesting = m_ui->label_Temperature_1->text().toFloat() * 10;
    if (m_ui->checkBox_t2->isChecked())
        dialog_report->data_report.temper2StartTesting = m_ui->label_Temperature_2->text().toFloat() * 10;
}


void Stend::pushStop(QDateTime time) {
    m_ui->label_time_end->setText(time.toString(time_format::TIME_FORMAT_SEC));
    QFont font = m_ui->pushButton_Start->font();
    font.setBold(false);
    m_ui->pushButton_Start->setFont(font);
    m_ui->pushButton_Start->setText("СТАРТ");
    mode = VIEW;
}

void Stend::stopTesting(QDateTime time) {
    chart->timerStop();
    if (m_ui->checkBox_pr1->isChecked())
        dialog_report->data_report.pressure1EndTesting = m_ui->label_Pressure_1->text().toFloat() * 10;
    if (m_ui->checkBox_pr2->isChecked())
        dialog_report->data_report.pressure2EndTesting = m_ui->label_Pressure_2->text().toFloat() * 10;
    if (m_ui->checkBox_pr3->isChecked())
        dialog_report->data_report.pressure3EndTesting = m_ui->label_Pressure_3->text().toFloat() * 10;
    if (m_ui->checkBox_t1->isChecked())
        dialog_report->data_report.temper1EndTesting = m_ui->label_Temperature_1->text().toFloat() * 10;
    if (m_ui->checkBox_t2->isChecked())
        dialog_report->data_report.temper2EndTesting = m_ui->label_Temperature_2->text().toFloat() * 10;

    m_ui->tableWidget_Result->insertRow(m_ui->tableWidget_Result->rowCount());

    auto tt = time.toSecsSinceEpoch() -  timeStartTimer.toSecsSinceEpoch();

    for (int i = 0; i < m_ui->tableWidget_Result->columnCount(); i++) {
        m_ui->tableWidget_Result->setItem(m_ui->tableWidget_Result->rowCount()-1, i, new QTableWidgetItem(""));
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, i)->setTextAlignment(Qt::AlignCenter);
    }

    m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 0)->setText(QDateTime::fromSecsSinceEpoch(tt).toString("mm:ss"));
    if (m_ui->checkBox_pr1->isChecked())
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 1)->setText(QString::number((dialog_report->data_report.pressure1EndTesting -
                                                                                                            dialog_report->data_report.pressure1StartTesting) / 10.0, 'f', 1));
    if (m_ui->checkBox_pr2->isChecked())
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 2)->setText(QString::number((dialog_report->data_report.pressure2EndTesting -
                                                                                                            dialog_report->data_report.pressure2StartTesting) / 10.0 , 'f', 1));
    if (m_ui->checkBox_pr3->isChecked())
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 3)->setText(QString::number((dialog_report->data_report.pressure3EndTesting -
                                                                                                            dialog_report->data_report.pressure3StartTesting) / 10.0, 'f', 1));
}


void Stend::clearData()
{
    this->on_pushButton_reset_min_clicked();
    this->on_pushButton_reset_max_clicked();
    this->clear_data_display();
    this->clearChart();
    stend_average_data.p1 = 0.0;
    stend_average_data.p2 = 0.0;
    stend_average_data.p3 = 0.0;
    stend_average_data.t1 = 0.0;
    stend_average_data.t2 = 0.0;
     max_volume_stend = {0.0, 0.0, 0.0, -40.0, -40.0};   //максимальное значение датчиков
     min_volume_stend = {0.0, 0.0, 0.0, 200.0, 200.0};   //минимальное значение датчиков
     max_volume_tenzo = {0.0};
     min_volume_tenzo = {0.0};

    counter_waiting_averag = 0;

    stend_data_for_print.clear();
}


double Stend::getTemperatureHeater()
{
    return m_ui->label_Temperature_2->text().toDouble();
}


//  печать отчета   //
void Stend::press_ok_dialog_report()
{
    chart->save_image_report();
    dialog_report->data_report.chart_image_patch = chart->get_chart_image_patch();
    l->setData(dialog_report->data_report, dialog_report->getTablePic());
    l->show();
}

/*  обновление на экране данных максимумов */
void Stend::updateMax(STEND_DATA max_stend, TENZO_DATA max_tenzo) {
    if (max_stend.p1 == 0.0 && max_stend.p2 == 0.0 && max_stend.p3 == 0.0 && max_stend.t1 == -40.0 && max_stend.t2 == -40.0)
        return;
    if (QString::number(max_stend.p1, 'f', 0) != "nan" && max_stend.p1)
        m_ui->label_max_pres1->setText(QString::number(max_stend.p1, 'f', 0) + " бар");
    if (QString::number(max_stend.p2, 'f', 0) != "nan" && max_stend.p2)
        m_ui->label_max_pres2->setText(QString::number(max_stend.p2, 'f', 0) + " бар");
    if (QString::number(max_stend.p3, 'f', 0) != "nan" && max_stend.p3)
        m_ui->label_max_pres3->setText(QString::number(max_stend.p3, 'f', 0) + " бар");
    if (QString::number(max_stend.t1, 'f', 0) != "nan" && max_stend.t1 > - 40)
        m_ui->label_max_temper1->setText(QString::number(max_stend.t1, 'f', 1) + " ˚C");
    if (QString::number(max_stend.t2, 'f', 0) != "nan" && max_stend.t2 > - 40)
        m_ui->label_max_temper2->setText(QString::number(max_stend.t2, 'f', 1) + " ˚C");
    if (QString::number(max_tenzo.w, 'f', 0) != "nan"  && std::abs(max_tenzo.w) < 10000)
        m_ui->label_max_weight->setText(QString::number(max_tenzo.w, 'f', 0) + " кг");
}

/*  обновление на экране данных минимумов  */
void Stend::updateMin(STEND_DATA min_stend, TENZO_DATA min_tenzo) {
    if (min_stend.p1 == 0.0 && min_stend.p2 == 0.0 && min_stend.p3 == 0.0 && min_stend.t1 == 200.0 && min_stend.t2 == 200.0)
        return;
    if (QString::number(min_stend.p1, 'f', 0) != "nan" && min_stend.p1 < 1000.0)
        m_ui->label_min_pres1->setText(QString::number(min_stend.p1, 'f', 0) + " бар");
    if (QString::number(min_stend.p2, 'f', 0) != "nan" && min_stend.p2 < 1000.0)
        m_ui->label_min_pres2->setText(QString::number(min_stend.p2, 'f', 0) + " бар");
    if (QString::number(min_stend.p3, 'f', 0) != "nan" && min_stend.p3 < 1000.0)
        m_ui->label_min_pres3->setText(QString::number(min_stend.p3, 'f', 0) + " бар");
    if (QString::number(min_stend.t1, 'f', 0) != "nan" && min_stend.t1  < 1000.0)
        m_ui->label_min_temper1->setText(QString::number(min_stend.t1, 'f', 1) + " ˚C");
    if (QString::number(min_stend.t2, 'f', 0) != "nan" && min_stend.t2  < 1000.0)
        m_ui->label_min_temper2->setText(QString::number(min_stend.t2, 'f', 1) + " ˚C");
    if (QString::number(min_tenzo.w, 'f', 0) != "nan" && std::abs(min_tenzo.w) < 10000)
        m_ui->label_min_weight->setText(QString::number(min_tenzo.w, 'f', 0) + " кг");
}

// Старт таймера
void Stend::start_Timer(int period) {
    if (m_ui->spinBox__duration_test->value())
        timer_test_duration->start(period);

    m_ui->spinBox__duration_test->setStyleSheet("background-color: Red; color: White");
    m_ui->spinBox__duration_test->setEnabled(false);
}


void Stend::stop_Timer() {
    timer_test_duration->stop();

    m_ui->pushButton_startTimer->setChecked(false);
    m_ui->spinBox__duration_test->setStyleSheet("background-color: Yellow; color: ");
    m_ui->spinBox__duration_test->setEnabled(true);

    alarm_window = new Alarmwindow(nullptr);
    alarm_window->setModal(true);
    alarm_window->show();

    QString str = "Для продолжения работы закройте окно";

    alarm_window->setText(str);
}

// действия по окончанию тестирования по таймеру
void Stend::slotTimerEndTest() {
    stop_Timer();
}

// очистка данных на дисплее
void Stend::clear_data_display() {
    m_ui->label_max_pres1->setText("");
    m_ui->label_max_pres2->setText("");
    m_ui->label_max_pres3->setText("");
    m_ui->label_max_temper1->setText("");
    m_ui->label_max_temper2->setText("");
    m_ui->label_max_weight->setText("");

    m_ui->label_min_pres1->setText("");
    m_ui->label_min_pres2->setText("");
    m_ui->label_min_pres3->setText("");
    m_ui->label_min_temper1->setText("");
    m_ui->label_min_temper2->setText("");
    m_ui->label_min_weight->setText("");

    m_ui->label_time_start->setText("");

    // удаление таблицы Результат
    while (m_ui->tableWidget_Result->rowCount())
        m_ui->tableWidget_Result->removeRow(m_ui->tableWidget_Result->rowCount() - 1);
}

// создание структуры данных для передачи в отчеты
void Stend::create_data_report(std::map<QDateTime, STEND_DATA> *log_data, std::map<QDateTime, TENZO_DATA> *log_data_tenzo) {

    QDateTime time_start{};
    QDateTime time_end{};

    if (!log_data->empty())
    {
        time_start = log_data->begin()->first;
        dialog_report->data_report.timeStart = time_start.toString(time_format::TIME_FORMAT_SEC);
        dialog_report->data_report.pressure1Start = std::round(log_data->begin()->second.p1);
        dialog_report->data_report.pressure2Start = std::round(log_data->begin()->second.p2);
        dialog_report->data_report.pressure3Start = std::round(log_data->begin()->second.p3);
        dialog_report->data_report.temper1Start = std::round(log_data->begin()->second.t1);
        dialog_report->data_report.temper2Start = std::round(log_data->begin()->second.t2);

        auto end = log_data->end();
        end--;
        time_end = end->first;

        dialog_report->data_report.pressure1End = std::round(end->second.p1);
        dialog_report->data_report.pressure2End = std::round(end->second.p2);
        dialog_report->data_report.pressure3End = std::round(end->second.p3);
        dialog_report->data_report.temper1End = std::round(end->second.t1);
        dialog_report->data_report.temper2End = std::round(end->second.t2);
        dialog_report->data_report.timeEnd = end->first.toString(time_format::TIME_FORMAT_SEC);

        dialog_report->data_report.pressure1Max = std::round(max_volume_stend.p1);
        dialog_report->data_report.pressure2Max = std::round(max_volume_stend.p2);
        dialog_report->data_report.pressure3Max = std::round(max_volume_stend.p3);
        dialog_report->data_report.temper1Max = std::round(max_volume_stend.t1);
        dialog_report->data_report.temper2Max = std::round(max_volume_stend.t2);

        dialog_report->data_report.pressure1Min = std::round(min_volume_stend.p1);
        dialog_report->data_report.pressure2Min = std::round(min_volume_stend.p2);
        dialog_report->data_report.pressure3Min = std::round(min_volume_stend.p3);
        dialog_report->data_report.temper1Min = std::round(min_volume_stend.t1);
        dialog_report->data_report.temper2Min = std::round(min_volume_stend.t2);

        //        dialog_report->data_report.pressure1DeltaTesting = dialog_report->data_report.pressure1EndTesting - dialog_report->data_report.pressure1StartTesting;
        //        dialog_report->data_report.temper1DeltaTesting = dialog_report->data_report.temper1EndTesting - dialog_report->data_report.temper1StartTesting;

        QDateTime duration = QDateTime::fromMSecsSinceEpoch(time_end.toMSecsSinceEpoch() - time_start.toMSecsSinceEpoch());
        duration = duration.addSecs(-3600 * 3);
        dialog_report->data_report.timeDuration = duration.toString("hh:mm:ss");

        QDateTime t_start{};
        QDateTime t_finish{};
        int state_old = 0;

        for (auto [t, data] : *log_data)
        {
            if (data.state == 1 && !state_old)
            {
                t_start = t;
                //                this->startTesting(t);
                dialog_report->data_report.timeStartTesting = t.toString("hh:mm:ss");
                dialog_report->data_report.pressure1StartTesting = data.p1;
                dialog_report->data_report.pressure2StartTesting = data.p2;
                dialog_report->data_report.pressure3StartTesting = data.p3;
                dialog_report->data_report.temper1StartTesting = data.t1;
                dialog_report->data_report.temper2StartTesting = data.t2;
            }
            if (data.state == 0 && state_old)
            {
                t_finish = t;
                //                this->stopTesting(t);
                dialog_report->data_report.timeEndTesting = t.toString("hh:mm:ss");
                QDateTime duration = QDateTime::fromMSecsSinceEpoch(t_finish.toMSecsSinceEpoch() - t_start.toMSecsSinceEpoch());
                duration = duration.addSecs(-3600 * 3);
                dialog_report->data_report.timeDurationTesting = duration.toString("hh:mm:ss");

                dialog_report->data_report.pressure1EndTesting = data.p1;
                dialog_report->data_report.pressure2EndTesting = data.p2;
                dialog_report->data_report.pressure3EndTesting = data.p3;
                dialog_report->data_report.temper1EndTesting = data.t1;
                dialog_report->data_report.temper2EndTesting = data.t2;

                dialog_report->data_report.pressure1DeltaTesting = dialog_report->data_report.pressure1StartTesting - dialog_report->data_report.pressure1EndTesting;
                dialog_report->data_report.pressure2DeltaTesting = dialog_report->data_report.pressure2StartTesting - dialog_report->data_report.pressure2EndTesting;
                dialog_report->data_report.pressure3DeltaTesting = dialog_report->data_report.pressure3StartTesting - dialog_report->data_report.pressure3EndTesting;
                dialog_report->data_report.temper1DeltaTesting = dialog_report->data_report.temper1StartTesting - dialog_report->data_report.temper1EndTesting;
                dialog_report->data_report.temper2DeltaTesting = dialog_report->data_report.temper2StartTesting - dialog_report->data_report.temper2EndTesting;
            }
            state_old = data.state;
        }
    }

    if (!log_data_tenzo->empty())
    {
        time_start = log_data_tenzo->begin()->first;
        dialog_report->data_report.tenzoStart = std::round(log_data_tenzo->begin()->second.w);

        auto end_t = log_data_tenzo->end();
        end_t--;
        time_end = end_t->first;
        dialog_report->data_report.tenzoEnd = std::round(end_t->second.w);

        dialog_report->data_report.tenzoMax = std::round(max_volume_tenzo.w);
        dialog_report->data_report.tenzoMin = std::round(min_volume_tenzo.w);
    }
}


void Stend::on_checkBox_pr1_stateChanged(int arg1) {
    m_ui->label_Pressure_1->setVisible(arg1);
    m_ui->label_min_pres1->setVisible(arg1);
    m_ui->label_max_pres1->setVisible(arg1);
}


void Stend::on_checkBox_pr2_stateChanged(int arg1) {
    m_ui->label_Pressure_2->setVisible(arg1);
    m_ui->label_min_pres2->setVisible(arg1);
    m_ui->label_max_pres2->setVisible(arg1);
}


void Stend::on_checkBox_pr3_stateChanged(int arg1) {
    m_ui->label_Pressure_3->setVisible(arg1);
    m_ui->label_min_pres3->setVisible(arg1);
    m_ui->label_max_pres3->setVisible(arg1);
}


void Stend::on_checkBox_t1_stateChanged(int arg1) {
    m_ui->label_Temperature_1->setVisible(arg1);
    m_ui->label_min_temper1->setVisible(arg1);
    m_ui->label_max_temper1->setVisible(arg1);
}


void Stend::on_checkBox_t2_stateChanged(int arg1) {
    m_ui->label_Temperature_2->setVisible(arg1);
    m_ui->label_min_temper2->setVisible(arg1);
    m_ui->label_max_temper2->setVisible(arg1);
}

void Stend::slotAveraging(int arg)
{
    emit  isAveraging(arg);
    averaging = arg;
}

void Stend::on_checkBox_weight_stateChanged(int arg1) {
    m_ui->label_weight->setVisible(arg1);
    m_ui->label_min_weight->setVisible(arg1);
    m_ui->label_max_weight->setVisible(arg1);
}


void Stend::on_pushButton_reset_min_clicked()
{
    if (stend_data.size())
    {
        min_volume_stend.p1 = stend_data.begin()->second.p1;
        min_volume_stend.p2 = stend_data.begin()->second.p2;
        min_volume_stend.p3 = stend_data.begin()->second.p3;
        min_volume_stend.t1 = stend_data.begin()->second.t1;
        min_volume_stend.t2 = stend_data.begin()->second.t2;
    }
    if (tenzo_data.size())
        min_volume_tenzo.w =static_cast<float>(tenzo_data.begin()->second.w);
}


void Stend::on_pushButton_reset_max_clicked()
{
    if (stend_data.size())
    {
        max_volume_stend.p1 = stend_data.begin()->second.p1;
        max_volume_stend.p2 = stend_data.begin()->second.p2;
        max_volume_stend.p3 = stend_data.begin()->second.p3;
        max_volume_stend.t1 = stend_data.begin()->second.t1;
        max_volume_stend.t2 = stend_data.begin()->second.t2;
    }
    if (tenzo_data.size())
        min_volume_tenzo.w =static_cast<float>(tenzo_data.begin()->second.w);
}


void Stend::resetAlarm()
{

}


void Stend::on_pushButton_startTimer_clicked()
{
    if (m_ui->pushButton_startTimer->isChecked())
        start_Timer(m_ui->spinBox__duration_test->value() * 60000 + 100);
    else {
        stop_Timer();
    }
}


void Stend::on_pushButton_clicked()
{
    chart->clearTimer();
}

