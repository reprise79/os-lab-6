#include "mainwindow.h"
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonObject>

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent){
    setupUi();

    net = new QNetworkAccessManager(this);
    connect(net, &QNetworkAccessManager::finished, this, &MainWindow::onGraphDataReceived);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::onTimerTick);

    timer->start(1000);

    sendRequest();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUi(){
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *layout = new QVBoxLayout(central);

    lblCurrent = new QLabel("Загрузка...", this);
    QFont f = lblCurrent->font();
    f.setPointSize(24);
    f.setBold(true);
    lblCurrent->setFont(f);
    lblCurrent->setAlignment(Qt::AlignCenter);
    layout->addWidget(lblCurrent);

    lblAvg = new QLabel("Средняя за период: -- °C", this);
    QFont fAvg = lblAvg->font();
    fAvg.setPointSize(14);
    lblAvg->setFont(fAvg);
    lblAvg->setAlignment(Qt::AlignCenter);
    lblAvg->setStyleSheet("border: 1px solid gray; padding: 5px; margin-bottom: 10px;");
    layout->addWidget(lblAvg);

    QHBoxLayout *filterLayout = new QHBoxLayout();

    dtStart = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(-3600));
    dtEnd = new QDateTimeEdit(QDateTime::currentDateTime());
    dtStart->setDisplayFormat("HH:mm:ss");
    dtEnd->setDisplayFormat("HH:mm:ss");

    QPushButton *btnApply = new QPushButton("Применить", this);
    connect(btnApply, &QPushButton::clicked, this, &MainWindow::sendRequest);

    QPushButton *btnReset = new QPushButton(">> Сейчас", this);
    connect(btnReset, &QPushButton::clicked, this, &MainWindow::onResetToNow);

    chkLive = new QCheckBox("Live Mode", this);
    chkLive->setChecked(true);

    filterLayout->addWidget(new QLabel("С:"));
    filterLayout->addWidget(dtStart);
    filterLayout->addWidget(new QLabel("По:"));
    filterLayout->addWidget(dtEnd);
    filterLayout->addWidget(chkLive);
    filterLayout->addWidget(btnApply);
    filterLayout->addWidget(btnReset);
    layout->addLayout(filterLayout);
    plot = new QwtPlot(this);
    plot->setTitle("Мониторинг Температуры");
    plot->setCanvasBackground(Qt::white);
    plot->insertLegend(new QwtLegend());

    QwtPlotGrid *grid = new QwtPlotGrid();
    grid->setMajorPen(Qt::lightGray, 0, Qt::DotLine);
    grid->attach(plot);

    curve = new QwtPlotCurve("Датчик");
    curve->setPen(Qt::blue, 2);
    curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
    curve->attach(plot);

    plot->setAxisScaleDraw(QwtPlot::xBottom, new QwtDateScaleDraw(Qt::LocalTime));
    plot->setAxisLabelRotation(QwtPlot::xBottom, -45.0);
    plot->setAxisTitle(QwtPlot::yLeft, "Celsius");

    layout->addWidget(plot);
    resize(900, 600);
}

void MainWindow::onTimerTick(){
    if (chkLive->isChecked())
    {
        QDateTime now = QDateTime::currentDateTime();

        dtEnd->blockSignals(true);
        dtEnd->setDateTime(now);
        dtEnd->blockSignals(false);

        sendRequest();
    }
}

void MainWindow::onResetToNow(){
    dtEnd->setDateTime(QDateTime::currentDateTime());
    sendRequest();
}

void MainWindow::sendRequest(){
    qint64 t1 = dtStart->dateTime().toSecsSinceEpoch();
    qint64 t2 = dtEnd->dateTime().toSecsSinceEpoch();

    QString url = QString("http://localhost:8080/api/data?start=%1&end=%2")
                      .arg(t1).arg(t2);

    net->get(QNetworkRequest(QUrl(url)));
}

void MainWindow::onGraphDataReceived(QNetworkReply *reply){
    if (reply->error() != QNetworkReply::NoError) {
        lblCurrent->setText("Ошибка сети!");
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (!doc.isArray()) {
        reply->deleteLater();
        return;
    }

    QJsonArray arr = doc.array();
    QPolygonF points;

    double lastTemp = 0;
    double sumTemp = 0;
    int count = 0;

    for (const QJsonValue &val : arr) {
        QJsonObject obj = val.toObject();

        double t = obj["t"].toDouble() * 1000.0;
        double v = obj["v"].toDouble();

        points << QPointF(t, v);
        lastTemp = v;

        sumTemp += v;
        count++;
    }

    if (points.isEmpty()) {
        lblAvg->setText("Средняя: --");
    } else {
        lblCurrent->setText(QString("Текущая: %1 °C").arg(lastTemp));

        double average = sumTemp / count;
        lblAvg->setText(QString("Средняя за период: %1 °C").arg(average, 0, 'f', 2));
    }

    curve->setSamples(points);
    plot->replot();

    plot->setAxisAutoScale(QwtPlot::xBottom);
    plot->setAxisAutoScale(QwtPlot::yLeft);

    reply->deleteLater();
}
