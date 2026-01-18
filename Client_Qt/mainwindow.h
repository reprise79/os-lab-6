#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QTimer>
#include <QLabel>
#include <QDateTimeEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QCheckBox>

#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_date_scale_draw.h>
#include <qwt_legend.h>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onTimerTick();
    void onResetToNow();
    void onGraphDataReceived(QNetworkReply *reply);

private:
    void setupUi();
    void sendRequest();

    QNetworkAccessManager *net;
    QTimer *timer;

    QLabel *lblCurrent;
    QLabel *lblAvg;

    QCheckBox *chkLive;

    QDateTimeEdit *dtStart;
    QDateTimeEdit *dtEnd;
    QwtPlot *plot;
    QwtPlotCurve *curve;
};

#endif
