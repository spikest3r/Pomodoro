#include "settings.h"
#include "about.h"
#include <QLabel>
#include <QComboBox>
#include <QSoundEffect>
#include <QAbstractItemView>
#include <QPushButton>
#include <QSettings>

settings::settings(QWidget *parent,
            int *workTime,
            int *shortBreakTime,
            int *longBreakTime,
            int *selectedSound,
            const QStringList *sounds) : QDialog(parent)
{
    setFixedSize(220,390);
    setWindowIcon(QIcon(":/icons/tomato"));

    // user input fields for settings
    QLabel *userWorkLabel = new QLabel("Work",this);
    QLabel *userBreakLabel = new QLabel("Break",this);
    QLabel *userLongBreakLabel = new QLabel("Long break",this);
    QLabel *soundLabel = new QLabel("Sound effect",this);

    QPushButton *btnAbout = new QPushButton("About software",this);
    QLabel *autoSave = new QLabel("To save, just close this window", this);

    static QSoundEffect previewSFX;
    previewSFX.setLoopCount(1);
    previewSFX.setVolume(0.5);

    sound = new QComboBox(this);

    int workT[3] = {*workTime / 3600, (*workTime % 3600) / 60, *workTime % 60};
    for(int i = 0; i < 3; i++) {
        userWork[i] = new QSpinBox(this);
        userWork[i]->setMaximum(59);
        userWork[i]->setGeometry(10+i*70 ,40,60,30);
        userWork[i]->setValue(workT[i]);
    }

    int breakT[3] = {*shortBreakTime / 3600, (*shortBreakTime % 3600) / 60, *shortBreakTime % 60};
    for(int i = 0; i < 3; i++) {
        userBreak[i] = new QSpinBox(this);
        userBreak[i]->setMaximum(59);
        userBreak[i]->setGeometry(10+i*70 ,120,60,30);
        userBreak[i]->setValue(breakT[i]);
    }

    int longBreakT[3] = {*longBreakTime / 3600, (*longBreakTime % 3600) / 60, *longBreakTime % 60};
    for(int i = 0; i < 3; i++) {
        userLongBreak[i] = new QSpinBox(this);
        userLongBreak[i]->setMaximum(59);
        userLongBreak[i]->setGeometry(10+i*70 ,200,60,30);
        userLongBreak[i]->setValue(longBreakT[i]);
    }

    userWorkLabel->setGeometry(10,10,200,30);
    userWorkLabel->setAlignment(Qt::AlignCenter);
    userBreakLabel->setGeometry(10,90,200,30);
    userBreakLabel->setAlignment(Qt::AlignCenter);
    userLongBreakLabel->setGeometry(10,170,200,30);
    userLongBreakLabel->setAlignment(Qt::AlignCenter);

    soundLabel->setGeometry(25,250,90,40);
    sound->setGeometry(100,250,100,40);

    sound->addItems(*sounds);
    sound->setCurrentIndex(*selectedSound);

    autoSave->setGeometry(10,300,200,40);
    autoSave->setAlignment(Qt::AlignCenter);

    btnAbout->setGeometry(10,340,200,40);

    connect(this, &QDialog::finished, this, [this, workTime, shortBreakTime, longBreakTime, selectedSound](int _){
        *workTime = userWork[0]->value() * 3600 + userWork[1]->value() * 60 + userWork[2]->value();
        *shortBreakTime = userBreak[0]->value() * 3600 + userBreak[1]->value() * 60 + userBreak[2]->value();
        *longBreakTime = userLongBreak[0]->value() * 3600 + userLongBreak[1]->value() * 60 + userLongBreak[2]->value();
        *selectedSound = sound->currentIndex();

        QSettings settings("spikest3r","PomodoroTimerApp");
        settings.setValue("workTime",*workTime);
        settings.setValue("shortBreakTime",*shortBreakTime);
        settings.setValue("longBreakTime",*longBreakTime);
        settings.setValue("selectedSound",*selectedSound);
    });

    QAbstractItemView *view = sound->view();
    connect(view, &QAbstractItemView::pressed, this, [sounds](const QModelIndex &index) {
        if(index.row() == 0) return;
        previewSFX.setSource(QUrl::fromLocalFile(":/sounds/" + (*sounds)[index.row()] + ".wav"));
        previewSFX.play();
    });

    connect(btnAbout, &QPushButton::pressed, this, []{
        about *dialogAbout = new about();
        dialogAbout->exec();
        delete dialogAbout;
    });
}

settings::~settings() {
    //destructor
}
