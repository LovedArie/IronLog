#include "services/Ladders.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "services/Controller.h"

namespace ironlog {

Ladders Ladders::load(const QString& dataDir) {
    Ladders out;
    const QDir dir(dataDir + "/ladders");
    for (const QString& name : dir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        QFile f(dir.filePath(name));
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        Joint joint;
        if (!jointFromString(o.value("joint").toString().toStdString(), joint)) continue;
        for (const QJsonValue& v : o.value("stages").toArray()) {
            const QJsonObject s = v.toObject();
            const int stage = s.value("stage").toInt();
            if (stage < 1 || stage > 4) continue;
            out.m_steps[static_cast<std::size_t>(joint)][static_cast<std::size_t>(stage - 1)] =
                {s.value("text").toString(), s.value("unlocks").toString()};
        }
        ++out.m_loaded;
    }
    return out;
}

const Ladders& Ladders::instance() {
    static const Ladders ladders =
        load(Controller::instance() ? Controller::instance()->dataDir() : QStringLiteral(":/data"));
    return ladders;
}

QString Ladders::text(Joint j, int stage) const {
    if (stage < 1 || stage > 4) return {};
    return m_steps[static_cast<std::size_t>(j)][static_cast<std::size_t>(stage - 1)].text;
}

QString Ladders::unlocks(Joint j, int stage) const {
    if (stage < 1 || stage > 4) return {};
    return m_steps[static_cast<std::size_t>(j)][static_cast<std::size_t>(stage - 1)].unlocks;
}

} // namespace ironlog
