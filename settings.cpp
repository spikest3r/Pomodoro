#include "settings.h"
#include "about.h"

#include <QLabel>
#include <QComboBox>
#include <QSoundEffect>
#include <QAbstractItemView>
#include <QPushButton>
#include <QCheckBox>
#include <QSettings>

#include "telemetry.h"

namespace {
constexpr char ORGANIZATION[] = "spikest3r";
constexpr char APPLICATION[] = "PomodoroTimerApp";
}

settings::settings(QWidget *parent,
                   int *workTime,
                   int *shortBreakTime,
                   int *longBreakTime,
                   int *selectedSound,
                   int *cyclesBeforeLongBreak,
                   int *totalCycles,
                   const QStringList *sounds)
    : QDialog(parent)
{
    setFixedSize(220, 540);
    setWindowIcon(QIcon(":/icons/tomato"));

    QSettings appSettings(ORGANIZATION, APPLICATION);

    // Labels
    QLabel *userWorkLabel = new QLabel("Work", this);
    QLabel *userBreakLabel = new QLabel("Break", this);
    QLabel *userLongBreakLabel = new QLabel("Long break", this);

    QLabel *userCyclesPerSetLabel =
        new QLabel("Cycles before long break:", this);

    QLabel *userTotalCyclesLabel =
        new QLabel("Total session cycles:", this);

    QLabel *soundLabel = new QLabel("Sound effect", this);

    QLabel *autoSave =
        new QLabel("To save, just close this window", this);

    // Controls
    QSpinBox *userCyclesPerSet = new QSpinBox(this);
    QSpinBox *userTotalCycles = new QSpinBox(this);

    sound = new QComboBox(this);

    QCheckBox *telemetryOptOut =
        new QCheckBox("Disable anonymous telemetry", this);

    QPushButton *btnAbout =
        new QPushButton("About software", this);

    // Sound preview
    static QSoundEffect previewSFX;
    previewSFX.setLoopCount(1);
    previewSFX.setVolume(0.5);

    // Time controls
    const int workT[3] = {
        *workTime / 3600,
        (*workTime % 3600) / 60,
        *workTime % 60
    };

    for (int i = 0; i < 3; ++i) {
        userWork[i] = new QSpinBox(this);
        userWork[i]->setMaximum(59);
        userWork[i]->setGeometry(10 + i * 70, 40, 60, 30);
        userWork[i]->setValue(workT[i]);
    }

    const int breakT[3] = {
        *shortBreakTime / 3600,
        (*shortBreakTime % 3600) / 60,
        *shortBreakTime % 60
    };

    for (int i = 0; i < 3; ++i) {
        userBreak[i] = new QSpinBox(this);
        userBreak[i]->setMaximum(59);
        userBreak[i]->setGeometry(10 + i * 70, 120, 60, 30);
        userBreak[i]->setValue(breakT[i]);
    }

    const int longBreakT[3] = {
        *longBreakTime / 3600,
        (*longBreakTime % 3600) / 60,
        *longBreakTime % 60
    };

    for (int i = 0; i < 3; ++i) {
        userLongBreak[i] = new QSpinBox(this);
        userLongBreak[i]->setMaximum(59);
        userLongBreak[i]->setGeometry(10 + i * 70, 200, 60, 30);
        userLongBreak[i]->setValue(longBreakT[i]);
    }

    // Labels
    userWorkLabel->setGeometry(10, 10, 200, 30);
    userWorkLabel->setAlignment(Qt::AlignCenter);

    userBreakLabel->setGeometry(10, 90, 200, 30);
    userBreakLabel->setAlignment(Qt::AlignCenter);

    userLongBreakLabel->setGeometry(10, 170, 200, 30);
    userLongBreakLabel->setAlignment(Qt::AlignCenter);

    // Cycle settings
    userCyclesPerSetLabel->setGeometry(10, 250, 200, 30);
    userCyclesPerSet->setGeometry(150, 250, 60, 30);
    userCyclesPerSet->setMinimum(1);
    userCyclesPerSet->setValue(*cyclesBeforeLongBreak);

    userTotalCyclesLabel->setGeometry(10, 300, 200, 30);
    userTotalCycles->setGeometry(150, 300, 60, 30);
    userTotalCycles->setMinimum(1);
    userTotalCycles->setValue(*totalCycles);

    // Sound
    soundLabel->setGeometry(25, 350, 90, 40);
    sound->setGeometry(100, 350, 100, 40);

    sound->addItems(*sounds);
    sound->setCurrentIndex(*selectedSound);

    // Telemetry
    telemetryOptOut->setGeometry(10, 400, 200, 30);

    // Default: telemetry enabled.
    // The checkbox represents opting OUT, so it is checked when
    // the stored opt-out flag is true.
    telemetryOptOut->setChecked(
        appSettings.value("telemetryOptOut", false).toBool()
        );

    // Auto-save notice
    autoSave->setGeometry(10, 430, 200, 40);
    autoSave->setAlignment(Qt::AlignCenter);

    // About
    btnAbout->setGeometry(10, 480, 200, 40);

    // Save settings whenever the dialog closes.
    connect(this, &QDialog::finished,
            this,
            [this,
             workTime,
             shortBreakTime,
             longBreakTime,
             selectedSound,
             cyclesBeforeLongBreak,
             userCyclesPerSet,
             totalCycles,
             userTotalCycles,
             telemetryOptOut](int) {

                *workTime =
                    userWork[0]->value() * 3600 +
                    userWork[1]->value() * 60 +
                    userWork[2]->value();

                *shortBreakTime =
                    userBreak[0]->value() * 3600 +
                    userBreak[1]->value() * 60 +
                    userBreak[2]->value();

                *longBreakTime =
                    userLongBreak[0]->value() * 3600 +
                    userLongBreak[1]->value() * 60 +
                    userLongBreak[2]->value();

                *selectedSound = sound->currentIndex();
                *cyclesBeforeLongBreak = userCyclesPerSet->value();
                *totalCycles = userTotalCycles->value();

                QSettings settings(ORGANIZATION, APPLICATION);

                settings.setValue("workTime", *workTime);
                settings.setValue("shortBreakTime", *shortBreakTime);
                settings.setValue("longBreakTime", *longBreakTime);
                settings.setValue("selectedSound", *selectedSound);
                settings.setValue("cyclesPerSet", *cyclesBeforeLongBreak);
                settings.setValue("totalCycles", *totalCycles);

                settings.setValue(
                    "telemetryOptOut",
                    telemetryOptOut->isChecked()
                    );
            });

    // Sound preview
    QAbstractItemView *view = sound->view();

    connect(view,
            &QAbstractItemView::pressed,
            this,
            [sounds](const QModelIndex &index) {
                if (index.row() == 0)
                    return;

                previewSFX.setSource(
                    QUrl::fromLocalFile(
                        ":/sounds/" + (*sounds)[index.row()] + ".wav"
                        )
                    );

                previewSFX.play();
            });

    // About dialog
    connect(btnAbout,
            &QPushButton::pressed,
            this,
            [] {
                SendAnalyticsPing("about_opened", "false");

                about *dialogAbout = new about();
                dialogAbout->exec();
                delete dialogAbout;
            });
}

settings::~settings()
{
}
