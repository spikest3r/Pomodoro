#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QSystemTrayIcon>
#include <QPushButton>
#include <QSoundEffect>
#include <QSpinBox>
#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shobjidl.h>
#endif

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr, QApplication *a = nullptr);
    ~Widget();

    int workTime = 25*60; // configurable, in seconds, default for focus session is 25 minutes
    int shortBreakTime = 5*60; // configurable, in seconds, default for short break is 5 minutes
    int longBreakTime = 15*60; // configurable, in seconds, default for long break is 15 minutes
    int selectedSound = 1; // 0 is no, 1+ is some sound from list
    int cyclesBeforeLongBreak = 4; // default is 4 before isLongBreak = true
    int totalCycles = 8; // one cycle is Work + any Break.
    void applyLoadedValues(); // apply loaded values from QSettings that we load in main.cpp
private:
    // components
    QTimer *timer;
    QLabel *currentTimer;
    QLabel *currentState;
    QLabel *currentCycle;
    QSystemTrayIcon *trayIcon;
    QPushButton *startButton;
    QPushButton *stopButton;
    QPushButton *settingsButton;
    QPushButton *sessionStats;
    QPushButton *skipPhase;
    QAction *toggle;
    QAction *stop;
    QAction *skip;
    QSoundEffect notificationSFX;

    #ifdef Q_OS_WIN
    HWND hwnd;
    ITaskbarList3* taskbar = nullptr;
    #endif

    // timing related variables
    bool isTimerRunning = false; // flag, is pomodoro is in progress
    bool isPaused = false; // flag, is pomodoro in progress but paused
    bool isBreak = false; // whether work or break
    bool isLongBreak = false; // whether we do long or short break

    const QStringList sounds = {"No sound","Calm","Simple","Ting","Tune","Xylo"};

    int currentTimerValue = workTime; // in seconds, by default it's workTime as that is first phase in pomodoro timer
    int currentPomodoroCycle = 1; // 1st cycle

    void updateTimerText();
    void updateWindowState();
    void resetFlags();
    QString getStateString();

    QStringList soundFiles;
    void playNotification();

    void stopTimer();
    void timerTick();
    bool showEndNotification = false;

    bool firstBoot = true;
    bool aboutToQuit = false;
    void trayIconExit();

    // trackable statistics
    int totalWorkTimeSeconds = 0;
    int totalBreakTimeSeconds = 0;
    int totalBreaks = 0;

protected:
    void closeEvent(QCloseEvent *event) override;
};
#endif // WIDGET_H
