#pragma once
// TodayVM — the few things the Today tab shows that no feature owns:
// what is already done today. The cards on Today (quest, notices, stretch,
// prehab) bring their own view models.

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

#include "services/Controller.h"

class TodayVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit TodayVM(QObject* parent = nullptr);
    static TodayVM* create(QQmlEngine*, QJSEngine*);

    // Everything finished today, in time order:
    // [{name, meta, kind: strength|cardio|sport|prehab|recovery|warmup|stretch, sessionId}]
    Q_INVOKABLE QVariantList doneToday() const;

private:
    ironlog::Controller* m_c;
};
