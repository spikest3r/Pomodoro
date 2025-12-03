#include <QApplication>
#ifndef PHRASES_H
#define PHRASES_H
class Phrases {
private:
    const static QString workQuotes[3];
    const static QString breakQuotes[3];
    const static QString longBreakQuotes[3];
    const static QString pomodoroFinishedQuotes[3];
public:
    static QString GetRandomQuote(bool isBreak, bool isLongBreak);
    static QString GetRandomFinishQuote();
};

#endif // PHRASES_H
