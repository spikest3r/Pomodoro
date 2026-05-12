#include "widget.h"

#include <QApplication>
#include <QSettings>

#pragma comment(lib, "Ole32.lib")

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QSettings settings("spikest3r","PomodoroTimerApp");

    Widget *w = new Widget(nullptr, &a);

    w->workTime = settings.value("workTime",25*60).toInt();
    w->shortBreakTime = settings.value("shortBreakTime",5*60).toInt();
    w->longBreakTime = settings.value("longBreakTime",15*60).toInt();
    w->selectedSound = settings.value("selectedSound",1).toInt();
    w->cyclesBeforeLongBreak = settings.value("cyclesPerSet",4).toInt();
    w->totalCycles = settings.value("totalCycles",8).toInt();
    w->applyLoadedValues();

    w->show();
    int result = a.exec();

    settings.setValue("workTime",w->workTime);
    settings.setValue("shortBreakTime",w->shortBreakTime);
    settings.setValue("longBreakTime",w->longBreakTime);
    settings.setValue("selectedSound",w->selectedSound);

    delete w;

    return result;
}
