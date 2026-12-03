#include "services/Programs.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "services/Controller.h"
#include "services/LogJson.h"

namespace ironlog {

namespace {
stats::VolumeTarget target(const QJsonValue& v, stats::VolumeTarget fallback = {}) {
    const QJsonArray a = v.toArray();
    return a.size() == 2 ? stats::VolumeTarget{a[0].toInt(), a[1].toInt()} : fallback;
}
} // namespace

Programs Programs::load(const QString& dataDir) {
    Programs out;
    const QDir dir(dataDir + "/programs");
    for (const QString& name : dir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        QFile f(dir.filePath(name));
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        Program p;
        p.id = toStd(o.value("id").toString());
        p.name = toStd(o.value("name").toString());
        p.blurb = toStd(o.value("blurb").toString());
        if (p.id.empty()) continue;
        for (const QJsonValue& v : o.value("week").toArray())
            p.week.push_back({toStd(v.toObject().value("kind").toString()), toStd(v.toObject().value("title").toString())});
        const QJsonObject slotObj = o.value("slots").toObject();
        for (const QJsonValue& v : o.value("slotOrder").toArray()) p.slotOrder.push_back(toStd(v.toString()));
        for (auto it = slotObj.begin(); it != slotObj.end(); ++it) {
            std::vector<std::string> patterns;
            for (const QJsonValue& v : it.value().toArray()) patterns.push_back(toStd(v.toString()));
            p.slotPatterns[toStd(it.key())] = patterns;
        }
        const QJsonObject targets = o.value("targets").toObject();
        p.defaultTarget = target(targets.value("default"));
        for (auto it = targets.begin(); it != targets.end(); ++it)
            if (it.key() != "default") p.muscleTargets[toStd(it.key())] = target(it.value(), p.defaultTarget);
        p.prehabPerWeek = o.value("prehabPerWeek").toInt(3);
        const QJsonObject exam = o.value("examWeek").toObject();
        p.examStrength = exam.value("strength").toInt(2);
        p.examCardio = exam.value("cardio").toInt(1);
        out.m_programs.push_back(std::move(p));
    }
    return out;
}

const Programs& Programs::instance() {
    static const Programs programs =
        load(Controller::instance() ? Controller::instance()->dataDir() : QStringLiteral(":/data"));
    return programs;
}

const Program* Programs::find(const std::string& id) const {
    for (const Program& p : m_programs)
        if (p.id == id) return &p;
    return nullptr;
}

const Program& Programs::of(const Log& log) const {
    if (const Program* p = find(log.profile.goalProgram)) return *p;
    if (const Program* p = find("general")) return *p;
    static const Program empty;
    return m_programs.empty() ? empty : m_programs.front();
}

} // namespace ironlog
