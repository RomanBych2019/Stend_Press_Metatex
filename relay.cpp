#include "relay.h"
#include "ui_relay.h"
#include <QDebug>

relay::relay(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::relay)
{
    relay_out.resize(8);
    ui->setupUi(this);
    ui->label_temper->setText("Уставка: " + QString::number(ustavka_heater, 10, 0) + "°C");
    pix_on = new  QPixmap (":/icons/pump_on.png");
    pix_off = new  QPixmap (":/icons/pump_off.png");

    ui->rel_waterheat->setPixmap(pix_off->scaled(ui->rel_waterheat->width(), ui->rel_waterheat->height(), Qt::KeepAspectRatio));
    ui->rel_pump->setPixmap(pix_off->scaled(ui->rel_pump->width(), ui->rel_pump->height(), Qt::KeepAspectRatio));
    ui->rel3->setPixmap(pix_off->scaled(ui->rel3->width(), ui->rel3->height(), Qt::KeepAspectRatio));
    ui->rel4->setPixmap(pix_off->scaled(ui->rel4->width(), ui->rel4->height(), Qt::KeepAspectRatio));
    ui->rel5->setPixmap(pix_off->scaled(ui->rel5->width(), ui->rel5->height(), Qt::KeepAspectRatio));
}


void relay::update_heater(double temperature)
{

    if (temperature == 0)
    {
        relay_out[0] = 0;
        ui->pushButton_heat->setChecked(false);
        heater_work = false;
//        ui->label_temp->setText("Температура:");
        ui->temperature->setText("--- °C");
        return;
    }

//    ui->label_temp->setText("Температура: " + QString::number(temperature, 10, 0) + "°C");
    ui->temperature->setText(QString::number(temperature, 10, 0) + "°C");

    if (heater_work)
    {
        if (temperature > ustavka_heater)
            relay_out[0] = 0;
        if (temperature < ustavka_heater - gisteresis_heater)
            relay_out[0] = 1;
    }
    else
        relay_out[0] = 0;
}


void relay::updateData(QModbusDataUnit unit)
{

//    qDebug() << unit.value(0);

    unit.value(0) & 1 ? ui->rel_waterheat->setPixmap(pix_on->scaled(ui->rel_waterheat->width(), ui->rel_waterheat->height(), Qt::KeepAspectRatio))
                      : ui->rel_waterheat->setPixmap(pix_off->scaled(ui->rel_waterheat->width(), ui->rel_waterheat->height(), Qt::KeepAspectRatio));

    (unit.value(0) & 2) >> 1 ? ui->rel_pump->setPixmap(pix_on->scaled(ui->rel_pump->width(), ui->rel_pump->height(), Qt::KeepAspectRatio))
                             : ui->rel_pump->setPixmap(pix_off->scaled(ui->rel_pump->width(), ui->rel_pump->height(), Qt::KeepAspectRatio));

    (unit.value(0) & 4) >> 2 ? ui->rel3->setPixmap(pix_on->scaled(ui->rel3->width(), ui->rel3->height(), Qt::KeepAspectRatio))
                             : ui->rel3->setPixmap(pix_off->scaled(ui->rel3->width(), ui->rel3->height(), Qt::KeepAspectRatio));

    (unit.value(0) & 8) >> 3 ?  ui->rel4->setPixmap(pix_on->scaled(ui->rel4->width(), ui->rel4->height(), Qt::KeepAspectRatio))
                              : ui->rel4->setPixmap(pix_off->scaled(ui->rel4->width(), ui->rel4->height(), Qt::KeepAspectRatio));

    (unit.value(0) & 16) >> 4 ?  ui->rel5->setPixmap(pix_on->scaled(ui->rel5->width(), ui->rel5->height(), Qt::KeepAspectRatio))
                              : ui->rel5->setPixmap(pix_off->scaled(ui->rel5->width(), ui->rel5->height(), Qt::KeepAspectRatio));
}

int relay::get_relay()
{
    int res = 0;
    for (auto i = 0; i < relay_out.size(); i++)
        res |=relay_out[i] << i;
    return res;
}


relay::~relay()
{
    delete ui;
}


void relay::on_pushButton_heat_clicked(bool checked)
{
    heater_work = checked;
}


void relay::on_pushButton_pump_clicked(bool checked)
{
    relay_out[1] = checked;
}


void relay::on_pushButton_relay3_clicked(bool checked)
{
    relay_out[2] = checked;
}


void relay::on_pushButton_relay4_clicked(bool checked)
{
    relay_out[3] = checked;
}


void relay::on_pushButton_relay5_clicked(bool checked)
{
    relay_out[4] = checked;
}


void relay::on_dial_temperature_valueChanged(int value)
{
    ustavka_heater = value;
    ui->label_temper->setText("Уставка: " + QString::number(ustavka_heater, 10, 0) + "°C");
}
