#include "widget.h"
#include "phrases.h"
#include "settings.h"
#include <QPushButton>
#include <QCloseEvent>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QTimer>
#include <QApplication>
#include <QTimeEdit>

Widget::Widget(QWidget *parent, QApplication *a)
    : QWidget(parent)
{
    setWindowTitle("Pomodoro");
    setFixedSize(220,250);
    setWindowIcon(QIcon(":/icons/tomato"));
    timer = new QTimer(this); // create timer

    // init system tray (for notifications)
    trayIcon = new QSystemTrayIcon;
    QMenu *trayMenu = new QMenu;
    toggle = new QAction("Start work"); // start/pause/resume
    stop = new QAction("Stop");
    QAction *quit = new QAction("Exit");
    trayMenu->addAction(toggle);
    trayMenu->addAction(stop);
    trayMenu->addSeparator();
    trayMenu->addAction(quit);
    trayIcon->setContextMenu(trayMenu);
    trayIcon->setIcon(QIcon(":/icons/tomato"));
    trayIcon->setToolTip("Pomodoro");
    trayIcon->show();

    QObject::connect(quit, &QAction::triggered, a, &QApplication::quit);

    QObject::connect(trayIcon,&QSystemTrayIcon::activated, this,[this](QSystemTrayIcon::ActivationReason activationReason) {
        if(activationReason == QSystemTrayIcon::Trigger) {
            showNormal();
            raise();
            activateWindow();
        }
    });

    // init components
    currentTimer = new QLabel("00:00:00",this); // label for timer value of current state
    currentTimer->setGeometry(10,10,200,50);
    currentTimer->setStyleSheet(R"(font-size:32px;)");
    currentTimer->setAlignment(Qt::AlignCenter);
    updateTimerText();

    currentState = new QLabel("Work",this); // label for current state
    currentState->setGeometry(10,40,200,50);
    currentState->setAlignment(Qt::AlignCenter);

    currentCycle = new QLabel("Cycle 1", this);
    currentCycle->setGeometry(10,60,200,50);
    currentCycle->setAlignment(Qt::AlignCenter);

    startButton = new QPushButton("Start work", this); // button to start/pause/resume pomodoro
    startButton->setGeometry(10,110,200,50);

    stopButton = new QPushButton("Stop",this); // button to fully stop and reset pomodoro
    stopButton->setGeometry(10,170,200,30);
    stopButton->setEnabled(false);

    settingsButton = new QPushButton("Settings",this);
    settingsButton->setGeometry(10,210,200,30);

    QObject::connect(startButton,&QPushButton::pressed,this,[this]{
        if(!isTimerRunning) {
            isTimerRunning = true;
            timer->start(1000); // fire timer every 1 second
            currentTimerValue = workTime;
            startButton->setText("Pause");
            toggle->setText("Pause");
            trayIcon->setToolTip("Pomodoro");
            stopButton->setEnabled(true);
            stop->setEnabled(true);
            settingsButton->setEnabled(false);
        } else {
            isPaused = !isPaused;
            if(isPaused) {
                startButton->setText("Resume");
                toggle->setText("Resume");
                timer->stop();
            } else {
                startButton->setText("Pause");
                toggle->setText("Pause");
                timer->start(1000); // fire timer every 1 second
            }
        }
        updateWindowState();
        updateTimerText();
    });
    QObject::connect(toggle, &QAction::triggered, startButton, &QPushButton::click);

    QObject::connect(stopButton,&QPushButton::pressed,this,[this] {
        if(isTimerRunning) {
            isTimerRunning = false;
            timer->stop();
            resetFlags();
            startButton->setText("Start work");
            toggle->setText("Start work");
            stopButton->setEnabled(false);
            stop->setEnabled(false);
            settingsButton->setEnabled(true);
            updateWindowState();
            // repaint button
            stopButton->setAttribute(Qt::WA_UnderMouse, false);
            stopButton->clearFocus();
            stopButton->update();

            currentTimerValue = workTime;
            updateTimerText();
        }
    });
    QObject::connect(stop, &QAction::triggered, stopButton, &QPushButton::click);

    QObject::connect(settingsButton, &QPushButton::pressed, this, [this]{
        settings *s = new settings(nullptr,&workTime,&shortBreakTime,&longBreakTime, &selectedSound, &sounds);

        s->exec();

        delete s; // cleanup

        // apply settings to window
        currentTimerValue = workTime;
        updateTimerText();
    });

    // init timer
    QObject::connect(timer,&QTimer::timeout,this,[this]{
        if(currentTimerValue > 0) {
            currentTimerValue--;
            updateTimerText();
        } else {
            // update flags
            isBreak = !isBreak;
            isLongBreak = currentPomodoroCycle % cyclesBeforeLongBreak == 0;
            if(!isBreak) currentPomodoroCycle++;
            // set timer time
            if(!isBreak) currentTimerValue = workTime;
            else {
                if(isLongBreak) currentTimerValue = longBreakTime;
                else currentTimerValue = shortBreakTime;
            }
            updateWindowState();
            updateTimerText();
            playNotification();
        }
    });
}

// override close and hide window instead of quitting
void Widget::closeEvent(QCloseEvent *event) {
    event->ignore();
    hide();
}

void Widget::updateTimerText() {
    int hours = currentTimerValue / 3600;
    int minutes = (currentTimerValue % 3600) / 60;
    int seconds = currentTimerValue % 60;

    QString timeStr = QString("%1:%2:%3")
        .arg(hours,2,10,QChar('0'))
        .arg(minutes,2,10,QChar('0'))
        .arg(seconds,2,10,QChar('0'));

    currentTimer->setText(timeStr);
    if(!isTimerRunning) {
        trayIcon->setToolTip("Pomodoro");
    } else {
        trayIcon->setToolTip(getStateString() +": " + timeStr);
    }
}

void Widget::updateWindowState() {
    currentCycle->setText(QString("Cycle %1").arg(currentPomodoroCycle));
    currentState->setText(getStateString());


    if(!isTimerRunning) {
        trayIcon->setIcon(QIcon(":/icons/tomato"));
        return;
    }
    if(isPaused) {
        trayIcon->setIcon(QIcon(":/icons/pause"));
        return;
    }
    if(!isBreak) {
        trayIcon->setIcon(QIcon(":/icons/work"));
        trayIcon->showMessage(QString("Work"),Phrases::GetRandomQuote(isBreak,isLongBreak));
        return;
    } else {
        if(isLongBreak)  {
            trayIcon->setIcon(QIcon(":/icons/long_break"));
            trayIcon->showMessage(QString("Long break"),Phrases::GetRandomQuote(isBreak,isLongBreak));
        } else {
            trayIcon->setIcon(QIcon(":/icons/break"));
            trayIcon->showMessage(QString("Break"),Phrases::GetRandomQuote(isBreak,isLongBreak));
        }
        return;
    }
}

QString Widget::getStateString() {
    if(!isBreak) {
        return "Work";
    } else {
        if(isLongBreak) {
            return "Long break";
        } else {
            return "Break";
        }
    }
}

void Widget::playNotification() {
    if(selectedSound == 0) return; // sound disabled
    static QSoundEffect soundEffect;
    soundEffect.setSource(QUrl::fromLocalFile(":/sounds/" + sounds[selectedSound] + ".wav"));
    soundEffect.setLoopCount(1);
    soundEffect.setVolume(0.5);
    soundEffect.play();
}

void Widget::resetFlags() {
    isTimerRunning = false;
    isPaused = false;
    isBreak = false;
    isLongBreak = false;
    currentPomodoroCycle = 1;
}

void Widget::applyLoadedValues() {
    // refresh ui with new data
    currentTimerValue = workTime;
    updateTimerText();
}

Widget::~Widget() {
    // destructor
}
