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
#include <QSettings>

#include <QGuiApplication>
#include <QWindow>

#include "telemetry.h"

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
    skip = new QAction("Skip");
    skip->setEnabled(false);
    stop->setEnabled(false);
    QAction *quit = new QAction("Exit");
    trayMenu->addAction(toggle);
    trayMenu->addAction(stop);
    trayMenu->addAction(skip);
    trayMenu->addSeparator();
    trayMenu->addAction(quit);
    trayIcon->setContextMenu(trayMenu);
    trayIcon->setIcon(QIcon(":/icons/tomato"));
    trayIcon->setToolTip("Pomodoro");
    trayIcon->show();

    #ifdef Q_OS_WIN
    // initialize taskbar inteface for progress bar on icon
    HRESULT hr = CoCreateInstance(
        CLSID_TaskbarList,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&taskbar)
        );

    if (SUCCEEDED(hr))
    {
        taskbar->HrInit();
    }

    hwnd = (HWND)window()->winId();
    #endif

    QObject::connect(quit, &QAction::triggered, this, &Widget::trayIconExit);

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
            sessionStats->setEnabled(false);
            skip->setEnabled(true);

            #ifdef Q_OS_WIN
            taskbar->SetProgressState(hwnd, TBPF_NORMAL);
            #endif

            SendAnalyticsPing("timer_started", "false");
        } else {
            isPaused = !isPaused;
            if(isPaused) {
                startButton->setText("Resume");
                toggle->setText("Resume");
                timer->stop();
                skipPhase->setEnabled(false);

                #ifdef Q_OS_WIN
                taskbar->SetProgressState(hwnd, TBPF_PAUSED);
                #endif

                SendAnalyticsPing("timer_manual_pause", "false");
            } else {
                startButton->setText("Pause");
                toggle->setText("Pause");
                timer->start(1000); // fire timer every 1 second
                skipPhase->setEnabled(true);

                #ifdef Q_OS_WIN
                taskbar->SetProgressState(hwnd, TBPF_NORMAL);
                #endif

                SendAnalyticsPing("timer_manual_resume", "false");
            }
        }
        updateWindowState();
        updateTimerText();
    });
    QObject::connect(toggle, &QAction::triggered, startButton, &QPushButton::click);

    QObject::connect(stopButton,&QPushButton::pressed,this,[this] {
        SendAnalyticsPing("timer_manual_stop", "false");
        stopTimer();
    });
    QObject::connect(stop, &QAction::triggered, stopButton, &QPushButton::click);

    QObject::connect(settingsButton, &QPushButton::pressed, this, [this]{
        SendAnalyticsPing("settings_opened", "false");

        settings *s = new settings(nullptr,&workTime,&shortBreakTime,&longBreakTime, &selectedSound, &cyclesBeforeLongBreak, &totalCycles, &sounds);

        s->exec();

        delete s; // cleanup

        // apply settings to window
        currentTimerValue = workTime;
        updateTimerText();
    });

    QObject::connect(sessionStats, &QPushButton::pressed, this, [this]{
        SendAnalyticsPing("stats_opened", "false");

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
        SendAnalyticsPing("phase_skipped", "false");
        currentTimerValue = 0;
        timerTick(); // timeout timer for seamless skip
    });

    QObject::connect(skip, &QAction::triggered, skipPhase, &QPushButton::click);

    // init timer
    QObject::connect(timer,&QTimer::timeout,this,[this]{
        timerTick();
    });

    QSettings st("spikest3r", "PomodoroTimerApp");
    // Show telemetry notice on first launch.
    if (!st.contains("telemetryOptOut")) {
        QMessageBox telemetryDialog;

        telemetryDialog.setWindowTitle("Anonymous Telemetry");
        telemetryDialog.setIcon(QMessageBox::Information);

        telemetryDialog.setText(
            "<b>Help improve Pomodoro Timer</b>"
            );

        telemetryDialog.setInformativeText(
            "Pomodoro Timer can send anonymous usage statistics "
            "to help improve the software.<br><br>"
            "No personal information is collected. "
            "You can change this choice at any time in Settings."
            );

        QPushButton *allowButton =
            telemetryDialog.addButton(
                "Allow telemetry",
                QMessageBox::AcceptRole
                );

        QPushButton *disableButton =
            telemetryDialog.addButton(
                "Disable telemetry",
                QMessageBox::RejectRole
                );

        telemetryDialog.exec();

        if (telemetryDialog.clickedButton() == disableButton) {
            st.setValue("telemetryOptOut", true);
        } else if (telemetryDialog.clickedButton() == allowButton) {
            st.setValue("telemetryOptOut", false);
        }
    }

    SendAnalyticsPing("app_opened", "false");
}

void Widget::trayIconExit() {
    aboutToQuit = true;
    QApplication::quit();
}

// override close and hide window instead of quitting
void Widget::closeEvent(QCloseEvent *event) {
    if(event->type() == QEvent::Close && !aboutToQuit) {
        event->ignore();
        hide();
        trayIcon->showMessage(QString("Pomodoro"),"The application is running in background!");
    } else if (aboutToQuit) {
        #ifdef Q_OS_WIN
        if (taskbar)
        {
            taskbar->Release();
        }
        #endif
        SendAnalyticsPing("app_closed", "false");
    }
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

    #ifdef Q_OS_WIN
    if(!isTimerRunning) {
        trayIcon->setToolTip("Pomodoro");
    } else {
        trayIcon->setToolTip(getStateString() +": " + timeStr);
    }
    #endif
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
        skip->setEnabled(false);

        currentTimerValue = workTime;
        updateTimerText();

        #ifdef Q_OS_WIN
        taskbar->SetProgressState(hwnd, TBPF_NOPROGRESS);
        #endif
    }
}

void Widget::timerTick() {
    if(currentTimerValue > 0) {
        currentTimerValue--;
        if(isBreak) totalBreakTimeSeconds++;
        else totalWorkTimeSeconds++;

        updateTimerText();

        int totalTime = 0;
        if(!isBreak) totalTime = workTime;
        else {
            if(!isLongBreak) totalTime = shortBreakTime;
            else totalTime = longBreakTime;
        }

        #ifdef Q_OS_WIN
        taskbar->SetProgressValue(
            hwnd,
            totalTime - currentTimerValue,
            totalTime
        );
        #endif
    } else {
        // update flags
        isBreak = !isBreak;
        isLongBreak = currentPomodoroCycle % (cyclesBeforeLongBreak) == 0;
        if(!isBreak) currentPomodoroCycle++;
        if(currentPomodoroCycle >= totalCycles && (isBreak)) {
            showEndNotification = true;
            stopTimer();
            playNotification();
            SendAnalyticsPing("timer_complete", "false");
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
        SendAnalyticsPing("timer_phase_complete", "false");
    }
}

Widget::~Widget() {
    // destructor
}
