#ifndef SETTINGS_H
#define SETTINGS_H

#include <QDialog>
#include <QSpinBox>
#include <QComboBox>
#include <QStringList>

class settings : public QDialog
{
    Q_OBJECT

public:
    settings(QWidget *parent = nullptr,
             int *workTime = nullptr,
             int *shortBreakTime = nullptr,
             int *longBreakTime = nullptr,
             int *selectedSound = nullptr,
             int *cyclesBeforeLongBreak = nullptr,
             int *totalCycles = nullptr,
             const QStringList *sounds = nullptr);
    ~settings();
private:
    // components
    QSpinBox* userWork[3];
    QSpinBox* userBreak[3];
    QSpinBox* userLongBreak[3];
    QComboBox *sound;
};

#endif // SETTINGS_H
