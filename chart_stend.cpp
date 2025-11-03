#include "chart_stend.h"
#include "ui_chart_stend.h"
#include <algorithm>

#include <QtCharts>
#include <QDateTime>
#include <QDebug>
#include <QPen>
#include <QThread>


class QCustomPlotUpdater : public QObject {
public:
    QCustomPlotUpdater(QPointer<QCustomPlot> const& plot)
        : plot_(plot),
          thread_(new QThread) {
        connect(thread_, &QThread::finished, this, &QObject::deleteLater);
        connect(thread_, &QThread::started, &updater_, qOverload<>(&QTimer::start));
        connect(&updater_, &QTimer::timeout, this, &QCustomPlotUpdater::replot);
        updater_.setInterval(std::chrono::milliseconds(500));
    }
    void start() {
        thread_->start();
    }

private:
    void replot() {
        plot_->replot(QCustomPlot::rpRefreshHint);
    }

    QPointer<QCustomPlot> plot_;
    QPointer<QThread> thread_;
    QTimer updater_;
};

Chart_stend::Chart_stend(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Chart_stend)
{
    ui->setupUi(this);
    customPlot = new QCustomPlot(); // Инициализируем графическое полотно

    auto* const updater = new QCustomPlotUpdater(customPlot);
    updater->start();

    ui->horizontalLayout->addWidget(customPlot);  // Устанавливаем customPlot в окно приложения

    customPlot->setInteraction(QCP::iRangeZoom,true);   // Включаем взаимодействие удаления/приближения
    customPlot->setInteraction(QCP::iRangeDrag, true);  // Включаем взаимодействие перетаскивания графика
    customPlot->axisRect()->setRangeDrag(Qt::Horizontal) ;   // Включаем перетаскивание только по горизонтальной оси
    customPlot->axisRect()->setRangeZoom(Qt::Horizontal);   // Включаем удаление/приближение только по горизонтальной оси
    customPlot->rescaleAxes(false);

    QSharedPointer<QCPAxisTickerDateTime> dateTimeTicker(new QCPAxisTickerDateTime);
    dateTimeTicker->setDateTimeFormat("hh:mm:ss.zzz");
    customPlot->xAxis->setTicker(dateTimeTicker);

    // Добавление графиков датчиков
    for (int i = 0; i < gr.COUNT; i++) {
        QCPGraph *graphic;          // Объявляем график
        if (i == gr.Weight)
            graphic = new QCPGraph(customPlot->xAxis, customPlot->yAxis2);
        else
            graphic = new QCPGraph(customPlot->xAxis, customPlot->yAxis);

        graphic->setLineStyle(QCPGraph::lsLine);
        graphic->setVisible(true);
        vec_grapics.push_back(graphic);
    }

    QColor col = QColorConstants::Svg::blue;
    ui->checkBoxPress_1->setStyleSheet(QString("color: %1").arg(col.name()));
    col = QColorConstants::Svg::darkblue;
    ui->checkBoxPress_2->setStyleSheet(QString("color: %1").arg(col.name()));
    col = QColorConstants::Svg::cyan;
    ui->checkBoxPress_3->setStyleSheet(QString("color: %1").arg(col.name()));
    col = QColorConstants::Svg::green;
    ui->checkBoxTemper_1->setStyleSheet(QString("color: %1").arg(col.name()));
    col = QColorConstants::Svg::darkgreen;
    ui->checkBoxTemper_2->setStyleSheet(QString("color: %1").arg(col.name()));

    QPen Pen;
    Pen.setWidthF(2);                //ширина линии
    Pen.setColor(QColor(Qt::blue)); // Устанавливаем цвет графика
    vec_grapics.at(gr.Pressure1)->setPen(Pen);
    vec_grapics.at(gr.Pressure1)->setName(gr.graph[gr.Pressure1].nam);       // Устанавливаем название
    Pen.setColor(QColor(Qt::darkBlue));
    vec_grapics.at(gr.Pressure2)->setPen(Pen);
    vec_grapics.at(gr.Pressure2)->setName(gr.graph[gr.Pressure2].nam);       // Устанавливаем название
    Pen.setColor(QColor(Qt::cyan));
    vec_grapics.at(gr.Pressure3)->setPen(Pen);
    vec_grapics.at(gr.Pressure3)->setName(gr.graph[gr.Pressure3].nam);       // Устанавливаем название
    Pen.setColor(QColor(Qt::green));
    vec_grapics.at(gr.Temperature1)->setPen(Pen);
    vec_grapics.at(gr.Temperature1)->setName(gr.graph[gr.Temperature1].nam);       // Устанавливаем название
    Pen.setColor(QColor(Qt::darkGreen));
    vec_grapics.at(gr.Temperature2)->setPen(Pen);
    vec_grapics.at(gr.Temperature2)->setName(gr.graph[gr.Temperature2].nam);       // Устанавливаем название
    Pen.setColor(QColor(Qt::red));
    vec_grapics.at(gr.Weight)->setPen(Pen);
    vec_grapics.at(gr.Weight)->setName(gr.graph[gr.Weight].nam);       // Устанавливаем название
    // Подключаем сигнал от Оси X об изменении видимого диапазона координат к СЛОТу для переустановки формата времени оси.
    //    connect(customPlot->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(slotRangeChanged(QCPRange)));

    // Подключаем сигналы событий мыши от полотна графика к слотам для их обработки
    connect(customPlot, &QCustomPlot::mouseDoubleClick, this, &Chart_stend::slotMousePress);

    // Подключаем сигналы событий мыши от полотна графика к слотам для их обработки
    connect(customPlot, &QCustomPlot::mousePress, this, &Chart_stend::slotRightMousePress);

    // Инициализируем трассировщики
    tracer = new QCPItemTracer(customPlot);
    tracer_2 = new QCPItemTracer(customPlot);
    tracer->setVisible(false);
    tracer_2->setVisible(false);

    title = new QCPTextElement(customPlot);
    title->setText("");
    title->setFont(QFont("sans", 10, QFont::Bold));
    // then we add it to the main plot layout:
    customPlot->plotLayout()->insertRow(0); // insert an empty row above the axis rect
    customPlot->plotLayout()->addElement(0, 0, title); // place the title in the empty cell we've just created

    QRegExp rx("^[A-Za-zА-Яа-я0-9.№_#() ]{48}$");
    QValidator *validator = new QRegExpValidator(rx, this);
    ui->lineEdit_name->setValidator(validator);

    //Включаем Легенду графика
    customPlot->legend->setVisible(true);

    QFont legendFont = font();  // start out with MainWindow's font..
    legendFont.setPointSize(7); // and make a bit smaller for legend
    customPlot->legend->setFont(legendFont);

    draggingLegend = false;

    connect(customPlot, SIGNAL(mouseMove(QMouseEvent*)), this, SLOT(mouseMoveSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(mousePress(QMouseEvent*)), this, SLOT(mousePressSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(mouseRelease(QMouseEvent*)), this, SLOT(mouseReleaseSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(beforeReplot()), this, SLOT(beforeReplot()));

    // Устанавливаем плавающую Легенду
    customPlot->axisRect()->insetLayout()->setInsetPlacement(0, QCPLayoutInset::ipFree);

    QRectF rect = customPlot->axisRect()->insetLayout()->insetRect(0);
    // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
    QPointF mousePoint((double)customPlot->axisRect()->width(), (double)customPlot->axisRect()->height());
    rect.moveTopLeft(mousePoint-dragLegendOrigin);
    customPlot->axisRect()->insetLayout()->setInsetRect(0, rect);

    newGrid();

    // первоначальное включение графиков

    if (ui->checkBoxPress_1->checkState())
        vec_grapics.at(gr.Pressure1)->setVisible(true);
    else
    {
        vec_grapics.at(gr.Pressure1)->removeFromLegend();
        vec_grapics.at(gr.Pressure1)->setVisible(false);
    }

    if (ui->checkBoxPress_2->checkState())
        vec_grapics.at(gr.Pressure2)->setVisible(true);
    else
    {
        vec_grapics.at(gr.Pressure2)->removeFromLegend();
        vec_grapics.at(gr.Pressure2)->setVisible(false);
    }

    if (ui->checkBoxPress_3->checkState())
        vec_grapics.at(gr.Pressure3)->setVisible(true);
    else
    {
        vec_grapics.at(gr.Pressure3)->removeFromLegend();
        vec_grapics.at(gr.Pressure3)->setVisible(false);
    }

    if (ui->checkBoxTemper_1->checkState())
        vec_grapics.at(gr.Temperature1)->setVisible(true);
    else
    {
        vec_grapics.at(gr.Temperature1)->removeFromLegend();
        vec_grapics.at(gr.Temperature1)->setVisible(false);
    }

    if (ui->checkBoxTemper_2->checkState())
        vec_grapics.at(gr.Temperature2)->setVisible(true);
    else
    {
        vec_grapics.at(gr.Temperature2)->removeFromLegend();
        vec_grapics.at(gr.Temperature2)->setVisible(false);
    }

    if (ui->checkBox_Tenzo->checkState())
        vec_grapics.at(gr.Weight)->setVisible(true);
    else
    {
        vec_grapics.at(gr.Weight)->removeFromLegend();
        vec_grapics.at(gr.Weight)->setVisible(false);
    }
    customPlot->rescaleAxes(true);
    allLabel = new QCPItemText(customPlot);
    allLabel->setText("");
}


Chart_stend::~Chart_stend()
{
}

//  нажатие правой кнопкой мыши
void Chart_stend::slotRightMousePress(QMouseEvent *event)
{
    if (event->button() == Qt::MouseButton::RightButton)
    {
        m_menu = new QMenu;
        QAction* exitAction = m_menu->addAction( "Добавить контрольную точку" );
        connect(exitAction, &QAction::triggered, this, [this, event] () { slotAddPodpis(event); });

        if (m_menu) {
            m_menu->exec(event->globalPos());
        }
    }
}

void Chart_stend::slotAddPodpis(QMouseEvent *event) {

    ui->checkBoxcontrolPoints->setChecked(true);

    QCPItemTracer *tr = new QCPItemTracer(customPlot);      // Трасировщик по точкам графика
    tr->setVisible(false);
    // Определяем координату X на графике, где был произведён клик мышью
    double coordX = customPlot->xAxis->pixelToCoord(event->pos().x());
    // По координате X клика мыши определим ближайшие координаты для трассировщика
    double coordY = customPlot->yAxis->pixelToCoord(event->pos().y());
    // По координате X клика мыши определим ближайшие координаты для трассировщика
    tr->setGraphKey(coordX);
    addPodpis(tr, coordX, coordY);
}

//  выделение фоном времени работы таймера
void Chart_stend::addRectangleColor(QDateTime time_stop)
{
    if (timer_start) {
        double coordXStop = (time_stop.toMSecsSinceEpoch() / 1000.0);

        while (rect.size())
        {
            delete rect.back();
            rect.pop_back();
        }

        QCPItemRect *xRect = new QCPItemRect(customPlot);
        xRect->setVisible(true);
        xRect->setPen(QPen(Qt::transparent));
        xRect->setBrush(QBrush(QColor(100,120,100,25)));
        xRect->topLeft->setType(QCPItemPosition::ptPlotCoords);
        xRect->topLeft->setCoords(coordXStart, 15000 );
        xRect->bottomRight->setType(QCPItemPosition::ptPlotCoords);
        xRect->bottomRight->setCoords(coordXStop, -15000);
        rect.push_back(xRect);
    }
}


void Chart_stend::addPodpis(QCPItemTracer *tr, double coordX, double coordY, QString legend)
{
    QCPItemLine *l = new QCPItemLine(customPlot);
    QPen Pen;
    Pen.setColor(QColor(Qt::gray)); // Устанавливаем цвет линии
    if (coordY != 5.0) {
        Pen.setWidthF(2);
        Pen.setStyle(Qt::DotLine);
    }
    else {
        Pen.setWidthF(1);
        Pen.setStyle(Qt::SolidLine);
    }
    l->setPen(Pen);
    lines.push_back(l);
    l->start->setCoords(coordX, 15000);
    l->end->setCoords(coordX, -15000);

    QCPItemText *textLabel = new QCPItemText(customPlot);
    label.push_back(textLabel);
    textLabel->setBrush(QBrush(Qt::white));
    textLabel->setText(' ' + QString::number(label.size()) + ' ');
    textLabel->setFont(QFont("sans", 9, QFont::Bold));
    textLabel->setPen(QPen(Qt::gray)); // show gray border around text
    textLabel->position->setCoords(coordX, coordY); // place position at center/top of axis rect
    allLabel->setBrush(QBrush(Qt::white));
    allLabel->setPositionAlignment(Qt::AlignLeft | Qt::AlignTop);
    allLabel->setTextAlignment (Qt::AlignLeft);
    allLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    allLabel->position->setCoords(0.01, 0.3);

    // подпись на график
    QString text{};
    std::vector<QString> str{};
    if (legend == "")
        str.push_back(QString::number(label.size()) + ". ");
    else if (legend == "Испытание")
        str.push_back(legend + ' ' + QString::number(label.size()) + ". ");
    else
        str.push_back(legend + ". ");

    label_legend.push_back(str);

    tr->setVisible(false);
    for (int i = 0; i < gr.COUNT;  i++) {
        if (customPlot->graph(i)->visible())
        {
            tr->setGraph(customPlot->graph(i));   // Трассировщик будет работать с графиком i
            tr->updatePosition();
            if (QString::number(tracer->position->value()) != "nan")
            {
                text += gr.graph[i].nam + ": " + QString::number(tr->position->value(), 'f', 1) + gr.graph[i].unit + " ";
            }
        }
    }
    label_legend.back().push_back(text);
    allLabel->setFont(QFont("sans", 8));
    text.clear();
    for (const auto &str : label_legend){
        for (auto s : str) {
            text +=s;
        }
        text += "\n";
    }
    text.chop(1);
    allLabel->setText(text);
    allLabel->setBrush(QBrush(Qt::white));

    // подпись в таблицу
    QLineEdit *line{};
    if (legend == "")
        line = new QLineEdit(QString::number(label.size()) + ". ");
    else if (legend == "Испытание")
        line = new QLineEdit(legend + ' ' + QString::number(label.size()) + ". ");
    else
        line = new QLineEdit(legend);

    ui->verticalLayout_legend->setAlignment(Qt::AlignTop);
    ui->verticalLayout_legend->addWidget(line);
    connect(line, SIGNAL(textEdited(QString)), this, SLOT(slotTextLegendChanget(QString)));
}


void Chart_stend::slotTextLegendChanget (const QString &text)
{
    for (int i = 0; i < ui->verticalLayout_legend->count(); i++)
    {
        QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(i)->widget());
        if (text == line->text())
        {
            label_legend.at(i).at(0) = text + ": ";
        }
    }

    QString t{};
    for (const auto &str : label_legend){
        for (auto s : str) {
            t +=s;
        }
        t += "\n";
    }
    t.chop(1);
    allLabel->setText(t);
}


void Chart_stend::updateStend(const STEND_DATA &stend, const QDateTime &timestamp)
{
    auto t = timestamp.toMSecsSinceEpoch() / 1000.0;

    vec_grapics.at(gr.Pressure1)->addData(t, stend.p1);
    vec_grapics.at(gr.Pressure2)->addData(t, stend.p2);
    vec_grapics.at(gr.Pressure3)->addData(t, stend.p3);
    vec_grapics.at(gr.Temperature1)->addData(t, stend.t1);
    vec_grapics.at(gr.Temperature2)->addData(t, stend.t2);

    float tmp_up = MAX_RANGE_VALUE;
    tmp_up = std::max(tmp_up, stend.p1);
    tmp_up = std::max(tmp_up, stend.p2);
    tmp_up = std::max(tmp_up, stend.p3);

    float tmp_down = MIN_RANGE_VALUE;
    tmp_down = std::min(tmp_down, stend.p1);
    tmp_down = std::min(tmp_down, stend.p2);
    tmp_down = std::min(tmp_down, stend.p3);

    if (ui->checkBox_autoScale->isChecked()){

        if (t > customPlot->xAxis->range().upper)
        {
            customPlot->xAxis->setRange(customPlot->xAxis->range().lower, customPlot->xAxis->range().upper + (customPlot->xAxis->range().upper - customPlot->xAxis->range().lower) / 2);
        }
        if (tmp_up > customPlot->yAxis->range().upper) {
            customPlot->yAxis->setRange(customPlot->yAxis->range().lower, tmp_up + 10.0);
        }
        if (tmp_down < customPlot->yAxis->range().lower) {
            customPlot->yAxis->setRange(tmp_down - 10, customPlot->yAxis->range().upper);
        }
    }
    addRectangleColor(timestamp);
}

void Chart_stend::updateTenzo(const TENZO_DATA &tenzo, const QDateTime &timestamp)
{

    auto t = timestamp.toMSecsSinceEpoch() / 1000.0;
    vec_grapics.at(gr.Weight)->addData(t, tenzo.w);
    addRectangleColor(timestamp);
}


void Chart_stend::replot()
{
    if (vec_grapics.size() > 1){
        customPlot->replot(QCustomPlot::rpRefreshHint);
    }
}

// Отрисовка сохраненных графиков
void Chart_stend::replot_save()
{
    for (auto i = 0; i < vec_grapics.size(); i++)
        vec_grapics.at(i)->setVisible(true);

    ui->checkBoxPress_1->setCheckState(Qt::Checked);
    ui->checkBoxPress_2->setCheckState(Qt::Checked);
    ui->checkBoxPress_3->setCheckState(Qt::Checked);
    ui->checkBoxTemper_1->setCheckState(Qt::Checked);
    ui->checkBoxTemper_2->setCheckState(Qt::Checked);
    ui->checkBox_Tenzo->setCheckState(Qt::Checked);
}

void Chart_stend::rescale()
{
    if (vec_grapics.size() > 1) {
        if (ui->checkBox_autoScale->isChecked()){
            customPlot->rescaleAxes(true);      // Масштабируем график по данным
        }
        else
            customPlot->rescaleAxes(false);
    }
}

void Chart_stend::clear()
{
    for (auto i = 0; i < vec_grapics.size(); i++)
        customPlot->graph(i)->data().data()->clear();

    MAX_RANGE_VALUE = 200.0;
    MIN_RANGE_VALUE = 0.0;

    on_pushButton_resetDuration_clicked();

    newGrid();

    deleteAllLegend();

    for (auto &r : rect)
        delete r;
    rect.clear();

    for (auto &r : rect_big)
        delete r;
    rect_big.clear();
}

void Chart_stend::clearTimer()
{

    for (auto &r : rect)
        delete r;
    rect.clear();

    for (auto &r : rect_big)
        delete r;
    rect_big.clear();
}

QString Chart_stend::getName()
{
    return ui->lineEdit_name->text();
}

void Chart_stend::setName(QString &str)
{
    ui->lineEdit_name->setText(str);
    title->setText(str);
}

void Chart_stend::timerStart(QDateTime time_start, QString legend)
{
    QCPItemTracer *tracer_start_timer = new QCPItemTracer(customPlot);
    tracer_start_timer->setGraphKey(time_start.toMSecsSinceEpoch() / 1000.0);
    tracer_start_timer->setGraph(customPlot->graph(gr.Pressure1));
    coordXStart = tracer_start_timer->position->key();
    timer_start = true;
    addPodpis(tracer_start_timer, coordXStart, {}, legend);
}

void Chart_stend::timerStop()
{
    timer_start = false;
    if (rect.size())
    {
        QCPItemRect *xRect = new QCPItemRect(customPlot);
        xRect->setVisible(true);
        xRect->setPen(QPen(Qt::transparent));
        xRect->setBrush(QBrush(QColor(100,120,100,25)));
        xRect->topLeft->setType(QCPItemPosition::ptPlotCoords);
        xRect->topLeft->setCoords(rect.back()->topLeft->coords());
        xRect->bottomRight->setType(QCPItemPosition::ptPlotCoords);
        xRect->bottomRight->setCoords(rect.back()->bottomRight->coords());

        delete rect.back();
        rect.pop_back();
        rect_big.push_back(xRect);
    }
}


bool Chart_stend::getStateTimer()
{
    return timer_start;
}


void Chart_stend::slotMousePress(QMouseEvent *event)
{
    tracer->setVisible(true);
    tracer_2->setVisible(true);
    // Определяем координату X на графике, где был произведён клик мышью
    double coordX = customPlot->xAxis->pixelToCoord(event->pos().x());

    // По координате X клика мыши определим ближайшие координаты для трассировщика
    tracer->setGraphKey(coordX);

    // Выводим координаты точки графика, где установился трассировщик, в lineEdit
    QDateTime timestamp;
    timestamp.setTime_t(tracer->position->key());

    for (int i = 0; i < gr.COUNT;  i++) {
        if (customPlot->graph(i)->visible())
        {
            tracer->setGraph(customPlot->graph(i));   // Трассировщик будет работать с графиком i
            tracer->updatePosition();
            if (QString::number(tracer->position->value()) != "nan")
            {
                customPlot->graph(i)->setName(gr.graph[i].nam + ": " + QString::number(tracer->position->value(), 'f', 1) + gr.graph[i].unit + " ");
            }
        }
        else
        {
            customPlot->graph(i)->setName(gr.graph[i].nam + ": ");
        }
    }

    auto _t = tracer->position->key();
    QTime t(0, 0, 0, 0);
    t = t.addSecs(double(_t) + 60*60*3);

    /*--- расчет разницы по времени между 2-мя кликами ---*/

    if (time.size() < 2)
        time.push_back(t);
    else
        time.at(1) = t;

    if (time.size() == 1)
    {
        ui->label_time1->setText("Начало: " + time.at(0).toString("hh:mm:ss.zzz"));
        tracer_2->setGraphKey(coordX);
        tracer_2->setPen(Qt::DashLine);
        tracer_2->updatePosition();
    }
    if (time.size() == 2)
    {
        ui->label_time2->setText("Окончание: " + time.at(1).toString("hh:mm:ss.zzz"));
        qint64 y, z;
        y = QTime::currentTime().secsTo(time.at(0));
        z = QTime::currentTime().secsTo(time.at(1));
        QTime t(0,0,0,0);
        t = t.addMSecs(1000 * double(std::abs(z-y)));
        ui->label_durtion_2_1->setText("Дельта: " + t.toString("hh:mm:ss"));
    }
}

void Chart_stend::on_checkBoxTemper_1_stateChanged(int arg1)
{
    vec_grapics.at(gr.Temperature1)->setVisible(arg1);
    arg1 ?  vec_grapics.at(gr.Temperature1)->addToLegend():  vec_grapics.at(gr.Temperature1)->removeFromLegend();
}

void Chart_stend::on_checkBoxTemper_2_stateChanged(int arg1)
{
    vec_grapics.at(gr.Temperature2)->setVisible(arg1);
    arg1 ?  vec_grapics.at(gr.Temperature2)->addToLegend():  vec_grapics.at(gr.Temperature2)->removeFromLegend();
}

void Chart_stend::on_checkBoxPress_1_stateChanged(int arg1)
{
    vec_grapics.at(gr.Pressure1)->setVisible(arg1);
    arg1 ?  vec_grapics.at(gr.Pressure1)->addToLegend():  vec_grapics.at(gr.Pressure1)->removeFromLegend();
}

void Chart_stend::on_checkBoxPress_2_stateChanged(int arg1)
{
    vec_grapics.at(gr.Pressure2)->setVisible(arg1);
    arg1 ?  vec_grapics.at(gr.Pressure2)->addToLegend():  vec_grapics.at(gr.Pressure2)->removeFromLegend();
}

void Chart_stend::on_checkBoxPress_3_stateChanged(int arg1)
{
    vec_grapics.at(gr.Pressure3)->setVisible(arg1);
    arg1 ?  vec_grapics.at(gr.Pressure3)->addToLegend():  vec_grapics.at(gr.Pressure3)->removeFromLegend();
}

void Chart_stend::on_checkBox_Tenzo_stateChanged(int arg1)
{
    vec_grapics.at(gr.Weight)->setVisible(arg1);
    arg1 ?  vec_grapics.at(gr.Weight)->addToLegend():  vec_grapics.at(gr.Weight)->removeFromLegend();
}

//void Chart_stend::on_pushButton_clicked()
//{
//    customPlot->rescaleAxes(true);
//}

void Chart_stend::on_pushButton_2_clicked()
{
    QDateTime timestamp = QDateTime::currentDateTime();
    chart_image_patch = "log/BMP/";
    chart_image_patch += timestamp.toString("dd.MM.yyyy_hh.mm");
    chart_image_patch += "_Stend_" + getName() + ".bmp";
    customPlot->saveBmp(chart_image_patch, 1000, 600);
}

void Chart_stend::save_image_report()
{
    on_pushButton_resetDuration_clicked();
    this->replot();

    QDateTime timestamp = QDateTime::currentDateTime();
    chart_image_patch = "log/BMP/";
    chart_image_patch += timestamp.toString("dd.MM.yyyy_hh.mm");
    chart_image_patch += "_stend_report_" + getName() + ".bmp";
    customPlot->saveBmp(chart_image_patch, 1000, 600);
}

void Chart_stend::on_lineEdit_name_textChanged(const QString &arg1)
{
    title->setText(arg1);
}

void Chart_stend::on_pushButton_resetDuration_clicked()
{
    time.clear();
    tracer->setVisible(false);
    tracer_2->setVisible(false);
    ui->label_time1->setText("");
    ui->label_time2->setText("");
    ui->label_durtion_2_1->setText("");

    vec_grapics[gr.Pressure1]->setName(gr.graph[gr.Pressure1].nam);
    vec_grapics[gr.Pressure2]->setName(gr.graph[gr.Pressure2].nam);
    vec_grapics[gr.Pressure3]->setName(gr.graph[gr.Pressure3].nam);

    vec_grapics[gr.Temperature1]->setName(gr.graph[gr.Temperature1].nam);
    vec_grapics[gr.Temperature2]->setName(gr.graph[gr.Temperature2].nam);

    vec_grapics[gr.Weight]->setName(gr.graph[gr.Weight].nam);
}

void Chart_stend::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control){
        customPlot->axisRect()->setRangeZoom(Qt::Vertical);
        customPlot->axisRect()->setRangeDrag(Qt::Vertical) ;   // Включаем перетаскивание по Y

        ui->pushButton_rem_leg->setText("Очистить");
    }
}

void Chart_stend::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control)
    {
        customPlot->axisRect()->setRangeZoom(Qt::Horizontal);
        customPlot->axisRect()->setRangeDrag(Qt::Horizontal) ;   // Включаем перетаскивание по X
        ui->pushButton_rem_leg->setText("Удалить");
    }
}

void Chart_stend::newGrid()
{
    auto time = QDateTime::currentDateTime().toSecsSinceEpoch();
    customPlot->xAxis->setRange(time, time + RANGE_TICKS_TO_DISPLAY);

    // Настраиваем шрифт по осям координат
    customPlot->xAxis->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->yAxis->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->yAxis2->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->xAxis->setLabel("час:мин:сек.мс");

    /* X Axis: Style */
    customPlot->xAxis->grid()->setPen(QPen(QColor(170, 170, 170, 255), 1, Qt::SolidLine));
    customPlot->xAxis->grid()->setSubGridPen(QPen(QColor(170, 170, 170, 255), 1, Qt::DotLine));
    customPlot->xAxis->grid()->setVisible(true);
    customPlot->xAxis->grid()->setSubGridVisible(true);
    customPlot->xAxis->setBasePen(QPen(QColor(170, 170, 170, 255)));
    customPlot->xAxis->setTickPen(QPen(QColor(170, 170, 170, 255)));
    customPlot->xAxis->setSubTickPen(QPen(QColor(170, 170, 170, 255)));
//    customPlot->xAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    customPlot->xAxis->setTickLabelColor(QColor(50, 50, 50, 255));
    customPlot->yAxis->setRange(MIN_RANGE_VALUE, MAX_RANGE_VALUE);

    /* Y Axis */
    customPlot->yAxis->grid()->setPen(QPen(QColor(170, 170, 170, 255), 1, Qt::SolidLine));
    customPlot->yAxis->grid()->setSubGridPen(QPen(QColor(170, 170, 170, 255), 1, Qt::DotLine));
    customPlot->yAxis->grid()->setVisible(true);
    customPlot->yAxis->grid()->setSubGridVisible(true);
    customPlot->yAxis->setBasePen(QPen(QColor(170, 170, 170, 255)));
    customPlot->yAxis->setTickPen(QPen(QColor(170, 170, 170, 255)));
    customPlot->yAxis->setSubTickPen(QPen(QColor(170, 170, 170, 255)));
//    customPlot->yAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    customPlot->yAxis->setTickLabelColor(QColor(50, 50, 50, 255));
    customPlot->yAxis->setLabel("Давление, бар. Температура, ˚C");

    customPlot->yAxis2->setVisible(true);
    customPlot->yAxis2->rescale(false);

    customPlot->yAxis2->setTickLabelColor(QColor(255, 50, 50, 255));
    customPlot->yAxis2->setRange(-10000.0, 10000.0);
    customPlot->yAxis2->setLabel("Нагрузка, кг");
}

QString Chart_stend::get_chart_image_patch()
{
    return chart_image_patch;
}

void Chart_stend::resizeX(QDateTime time_start, QDateTime time_end)
{
    customPlot->xAxis->setRange(time_start.toMSecsSinceEpoch() / 1000.0 - 30, time_end.toMSecsSinceEpoch() / 1000.0 + 30);
    this->replot();
}

void Chart_stend::on_checkBox_averaging_stateChanged(int arg1)
{
    emit isAveraging(arg1);
}


void Chart_stend::on_pushButton_rem_leg_clicked()
{
    if (ui->pushButton_rem_leg->text() == "Удалить")
    {
        if (ui->verticalLayout_legend->count() > 0)
        {
            QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(ui->verticalLayout_legend->count()-1)->widget());
            delete line;

            delete label.back();
            label.pop_back();

            delete lines.back();
            lines.pop_back();

            label_legend.pop_back();
            QString t{};
            for (const auto &str : label_legend){
                for (auto s : str) {
                    t +=s;
                }
                t += "\n";
            }
            allLabel->setText(t);
        }
    }
    else {
        deleteAllLegend();
    }
}


void Chart_stend::deleteAllLegend()
{
    while (ui->verticalLayout_legend->count())
    {
        QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(0)->widget());
        delete line;
    }

    while (label.size())
    {
        delete label.back();
        label.pop_back();
    }
    while (lines.size())
    {
        delete lines.back();
        lines.pop_back();
    }

    label_legend.clear();
    allLabel->setText("");
}


void Chart_stend::on_checkBox_legend_stateChanged(int arg1)
{
    customPlot->legend->setVisible(arg1);
}


void Chart_stend::on_checkBoxcontrolPoints_stateChanged(int arg1)
{
    allLabel->setVisible(arg1);
}

/*  двигаем легенду */

void Chart_stend::mouseMoveSignal(QMouseEvent *event)
{
    if (draggingLegend)
    {
        QRectF rect = customPlot->axisRect()->insetLayout()->insetRect(0);
        // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
        QPointF mousePoint((event->pos().x()-customPlot->axisRect()->left())/(double)customPlot->axisRect()->width(),
                           (event->pos().y()-customPlot->axisRect()->top())/(double)customPlot->axisRect()->height());
        rect.moveTopLeft(mousePoint-dragLegendOrigin);
        customPlot->axisRect()->insetLayout()->setInsetRect(0, rect);
        customPlot->replot();
    }
}

void Chart_stend::mousePressSignal(QMouseEvent *event)
{
    if (customPlot->legend->selectTest(event->pos(), false) > 0)
    {
        customPlot->setInteraction(QCP::iRangeZoom,false);   // Выключаем взаимодействие удаления/приближения
        customPlot->setInteraction(QCP::iRangeDrag, false);  // Выключаем взаимодействие перетаскивания графика
        draggingLegend = true;
        // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
        QPointF mousePoint((event->pos().x()-customPlot->axisRect()->left())/(double)customPlot->axisRect()->width(),
                           (event->pos().y()-customPlot->axisRect()->top())/(double)customPlot->axisRect()->height());
        dragLegendOrigin = mousePoint-customPlot->axisRect()->insetLayout()->insetRect(0).topLeft();
    }
}

void Chart_stend::mouseReleaseSignal(QMouseEvent *event)
{
    Q_UNUSED(event)
    draggingLegend = false;
    customPlot->setInteraction(QCP::iRangeZoom,true);   // Включаем взаимодействие удаления/приближения
    customPlot->setInteraction(QCP::iRangeDrag, true);  // Включаем взаимодействие перетаскивания графика
}

void Chart_stend::beforeReplot()
{
    // this is to prevent the legend from stretching if the plot is stretched.
    // Since we've set the inset placement to be ipFree, the width/height of the legend
    // is also defined in axisRect coordinates (0..1) and thus would stretch.
    // This is due to change in a future release (probably QCP 2.0) since it's basically a design mistake.
    customPlot->legend->setMaximumSize(customPlot->legend->minimumOuterSizeHint());
}


void Chart_stend::on_pushButton_AutoScale_clicked()
{
    customPlot->rescaleAxes(true);
    customPlot->yAxis2->setRange(-10000, 10000);
    customPlot->replot();
}
