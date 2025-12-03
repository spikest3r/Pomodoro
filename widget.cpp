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
#include <QMessageBox>

Widget::Widget(QWidget *parent, QApplication *a)
    : QWidget(parent)
{
    setWindowTitle("Pomodoro");
    setFixedSize(220,270);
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
    startButton->setGeometry(10,110,100,50);

    stopButton = new QPushButton("Stop",this); // button to fully stop and reset pomodoro
    stopButton->setGeometry(110,110,100,50);
    stopButton->setEnabled(false);

    settingsButton = new QPushButton("Settings",this);
    settingsButton->setGeometry(10,230,200,30);

    sessionStats = new QPushButton("Session stats", this);
    sessionStats->setGeometry(10, 190, 200,30);
    sessionStats->setEnabled(false);

    skipPhase = new QPushButton("Skip", this);
    skipPhase->setGeometry(10, 160, 200,30);
    skipPhase->setEnabled(false);

    QObject::connect(startButton,&QPushButton::pressed,this,[this]{
        if(!isTimerRunning) {
            isTimerRunning = true;
            firstBoot = false; // for session stats
            totalWorkTimeSeconds = 0;
            totalBreakTimeSeconds = 0;
            totalBreaks = 0;

            timer->start(1000); // fire timer every 1 second
            currentTimerValue = workTime;
            startButton->setText("Pause");
            toggle->setText("Pause");
            trayIcon->setToolTip("Pomodoro");
            stopButton->setEnabled(true);
            stop->setEnabled(true);
            settingsButton->setEnabled(false);
            skipPhase->setEnabled(true);
        } else {
            isPaused = !isPaused;
            if(isPaused) {
                startButton->setText("Resume");
                toggle->setText("Resume");
                timer->stop();
                skipPhase->setEnabled(false);
            } else {
                startButton->setText("Pause");
                toggle->setText("Pause");
                timer->start(1000); // fire timer every 1 second
                skipPhase->setEnabled(true);
            }
        }
        updateWindowState();
        updateTimerText();
    });
    QObject::connect(toggle, &QAction::triggered, startButton, &QPushButton::click);

    QObject::connect(stopButton,&QPushButton::pressed,this,[this] {
        stopTimer();
    });
    QObject::connect(stop, &QAction::triggered, stopButton, &QPushButton::click);

    QObject::connect(settingsButton, &QPushButton::pressed, this, [this]{
        settings *s = new settings(nullptr,&workTime,&shortBreakTime,&longBreakTime, &selectedSound, &cyclesBeforeLongBreak, &totalCycles, &sounds);

        s->exec();

        delete s; // cleanup

        // apply settings to window
        currentTimerValue = workTime;
        updateTimerText();
    });

    QObject::connect(sessionStats, &QPushButton::pressed, this, [this]{
        float convertedWorkTime = totalWorkTimeSeconds >= 60 ? (float)(totalWorkTimeSeconds) / 60.0f : totalWorkTimeSeconds;
        float convertedBreakTime = totalBreakTimeSeconds >= 60 ? (float)(totalBreakTimeSeconds) / 60.0f : totalBreakTimeSeconds;

        bool workInSeconds = totalWorkTimeSeconds < 60;
        bool breakInSeconds = totalBreakTimeSeconds < 60;

        QMessageBox::information(this, "Session stats",
                                 QString("Total work time: %1 %2\nTotal break time: %3 %4\nBreaks made: %5 times")
                                     .arg(convertedWorkTime)
                                     .arg(workInSeconds ? "seconds" : "minutes")
                                     .arg(convertedBreakTime)
                                     .arg(breakInSeconds ? "seconds" : "minutes")
                                     .arg(totalBreaks));
    });

    QObject::connect(skipPhase, &QPushButton::pressed, this, [this]{
        currentTimerValue = 0;
        timerTick(); // timeout timer for seamless skip
    });

    // init timer
    QObject::connect(timer,&QTimer::timeout,this,[this]{
        timerTick();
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
        if(showEndNotification) {
            showEndNotification = false;
            trayIcon->showMessage(QString("Pomodoro"),Phrases::GetRandomFinishQuote());
        }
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

void Widget::stopTimer() {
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
        skipPhase->setEnabled(false);
        sessionStats->setEnabled(!isTimerRunning && !firstBoot);

        currentTimerValue = workTime;
        updateTimerText();
    }
}

void Widget::timerTick() {
    if(currentTimerValue > 0) {
        currentTimerValue--;
        if(isBreak) totalBreakTimeSeconds++;
        else totalWorkTimeSeconds++;
        updateTimerText();
    } else {
        // update flags
        isBreak = !isBreak;
        isLongBreak = currentPomodoroCycle % (cyclesBeforeLongBreak) == 0;
        if(!isBreak) currentPomodoroCycle++;
        if(currentPomodoroCycle >= totalCycles && (isBreak)) {
            showEndNotification = true;
            stopTimer();
            playNotification();
            return;
        }
        // set timer time
        if(!isBreak) currentTimerValue = workTime;
        else {
            if(isLongBreak) currentTimerValue = longBreakTime;
            else currentTimerValue = shortBreakTime;
            totalBreaks++;
        }
        updateWindowState();
        updateTimerText();
        playNotification();
    }
}

Widget::~Widget() {
    // destructor
}
