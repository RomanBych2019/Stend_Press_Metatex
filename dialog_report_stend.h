#ifndef DIALOG_REPORT_STEND_H
#define DIALOG_REPORT_STEND_H

#include <QDialog>
#include <QTableWidget>

namespace Ui {
  class Dialog_report_stend;
}

class Dialog_report : public QDialog
{
  Q_OBJECT

public:
  explicit Dialog_report(QWidget *parent = nullptr);

    QTableWidget* getTablePic();

    struct Set_report {
        QString description;        //  Описание
        QString prodCode;           //  Шифр изделия
        QString serialNumber;       //  Серийный номер
        quint16 testPressure;       //  Давление испытания, бар
        qint16 testTemperature;    //  Температура испытания, С
        quint16 testWeight;         //  Вес испытания, кг
        QString testOperator;       //  Оператор
        QString testEngineer;       //  Инженер
        QString information;        //  Прочая информация
        QString timeStart;          //  Время начала работы
        QString timeDuration;       //  Длительность работы
        QString timeEnd;            //  Время окончания работы
        QString meters;             //  Измерительные приборы
        quint16 pressure1Start;      //  Давление1 начала работы
        quint16 pressure1End;        //  Давление1 окончания работы
        quint16 pressure1Max;        //  Максимальное давление1 при работы
        quint16 pressure1Min;        //  Минимальное давление1 при работы
        quint16 pressure2Start;      //  Давление2 начала работы
        quint16 pressure2End;        //  Давление2 окончания работы
        quint16 pressure2Max;        //  Максимальное давление2 при работы
        quint16 pressure2Min;        //  Минимальное давление2 при работы
        quint16 pressure3Start;      //  Давление3 начала работы
        quint16 pressure3End;        //  Давление3 окончания работы
        quint16 pressure3Max;        //  Максимальное давление3 работе
        quint16 pressure3Min;        //  Минимальное давление3 работе
        qint16 temper1Start;        //  Tемпература1 начала работы
        qint16 temper1End;          //  Tемпература1 окончания работы
        qint16 temper1Max;          //  Максимальная температура1 за время работы
        qint16 temper1Min;          //  Минимальная температура1 за время работы
        qint16 temper2Start;        //  Tемпература2 начала работы
        qint16 temper2End;          //  Tемпература2 окончания работы
        qint16 temper2Max;          //  Максимальная температура2 за время работы
        qint16 temper2Min;          //  Минимальная температура2 за время работы
        qint16 tenzoMax;          //  Максимальная нагрузка работы
        qint16 tenzoMin;          //  Минимальная нагрузка работы
        qint16 tenzoStart;      //  Нагрузка начала работы
        qint16 tenzoEnd;        //  Нагрузка окончания работы

        QString timeStartTesting;            //  Время старта испытания
        QString timeEndTesting;            //  Время финиша испытания
        QString timeDurationTesting;            //  Длительность испытания

        quint16 pressure1StartTesting;      //  Давление1 начала испытания
        quint16 pressure1EndTesting;        //  Давление1 окончания испытания
        quint16 pressure2StartTesting;      //  Давление2 начала испытания
        quint16 pressure2EndTesting;        //  Давление3 окончания испытания
        quint16 pressure3StartTesting;      //  Давление3 начала испытания
        quint16 pressure3EndTesting;        //  Давление1 окончания испытания
        qint16 pressure1DeltaTesting;        //  Изменение давления1 за время испытания
        qint16 pressure2DeltaTesting;        //  Изменение давления2 за время испытания
        qint16 pressure3DeltaTesting;        //  Изменение давления3 за время испытания
        qint16 temper1StartTesting;        //  Tемпература1 начала испытания
        qint16 temper1EndTesting;          //  Tемпература1 окончания испытания
        qint16 temper2StartTesting;        //  Tемпература1 начала испытания
        qint16 temper2EndTesting;          //  Tемпература1 окончания испытания
        qint16 temper1DeltaTesting;        //  Изменение температуры1 за время испытания
        qint16 temper2DeltaTesting;        //  Изменение температуры2 за время испытания
        QString chart_image_patch;  //  файл скриншота графика

    };

    Set_report data_report{};
    void set_prodCode(QString);

   const Set_report get_data();
   ~Dialog_report();

signals:
    void press_ok();


private slots:
    void on_buttonBox_accepted();
    void on_clear_clicked();

//    void on_description_textChanged(const QString &arg1);

//    void on_prodCode_textChanged(const QString &arg1);

//    void on_serialNumber_textChanged(const QString &arg1);

//    void on_testPressure_valueChanged(int arg1);

//    void on_testTemperature_valueChanged(int arg1);

//    void on_testWeight_valueChanged(int arg1);

//    void on_meters_currentTextChanged(const QString &arg1);

//    void on_information_textChanged();

//    void on_testOperator_currentTextChanged(const QString &arg1);

//    void on_testEngineer_editTextChanged(const QString &arg1);


    void on_pushButton_addPic_clicked();
    void on_pushButton_dellPic_clicked();
    void on_pushButton_load_2_clicked();
    void on_pushButton_save_2_clicked();

private:
  Ui::Dialog_report_stend *ui;
};

#endif // DIALOG_REPORT_STEND_H
