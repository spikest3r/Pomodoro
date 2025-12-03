#include <QApplication>
#include "phrases.h"

const QString Phrases::workQuotes[3] = {
    QStringLiteral("Work it like you mean it! ⚒️"),
    QStringLiteral("Ready, set, work! 💻"),
    QStringLiteral("Work time, let’s crush it! 💪")
};

const QString Phrases::breakQuotes[3] = {
    QStringLiteral("Take a short break! 🍵"),
    QStringLiteral("Time to rest your eyes. 👀"),
    QStringLiteral("Stretch a little! 🏋️")
};

const QString Phrases::longBreakQuotes[3] = {
    QStringLiteral("Enjoy your long break! 🔔"),
    QStringLiteral("Relax and recharge! 💤"),
    QStringLiteral("Take time to unwind. 🤌")
};

const QString Phrases::pomodoroFinishedQuotes[3] = {
    QStringLiteral("Pomodoro complete! You crushed it 🍅"),
    QStringLiteral("You rocked that session! High five! ✋"),
    QStringLiteral("Mission accomplished 🚀")
};

QString Phrases::GetRandomQuote(bool isBreak, bool isLongBreak) {
    if(isBreak) {
        if(isLongBreak) {
            // long break quote
            return longBreakQuotes[rand() % 3];
        } else {
            // break quote
            return breakQuotes[rand() % 3];
        }
    } else {
        // work quote
        return workQuotes[rand() % 3];
    }
}

QString Phrases::GetRandomFinishQuote() {
    return pomodoroFinishedQuotes[rand() % 3];
}
