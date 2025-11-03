#pragma once

#include <QBitArray>
#include <QWidget>
#include "QModbusDataUnit"




namespace Ui {
class relay;
}

class relay : public QWidget
{
    Q_OBJECT

public:
    explicit relay(QWidget *parent = nullptr);
    void update_heater(double temperature);
    void updateData(QModbusDataUnit unit);
    int get_relay();

    ~relay();


private slots:
    void on_pushButton_heat_clicked(bool checked);
    void on_pushButton_pump_clicked(bool checked);
    void on_pushButton_relay3_clicked(bool checked);
    void on_pushButton_relay4_clicked(bool checked);
    void on_pushButton_relay5_clicked(bool checked);
    void on_dial_temperature_valueChanged(int value);

private:
    QBitArray relay_out;
    bool heater_work = false;
    double ustavka_heater = 20.0;
    double gisteresis_heater = 0.5;
    QPixmap *pix_on;
    QPixmap *pix_off;

    Ui::relay *ui;
};

