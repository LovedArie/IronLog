#include "services/CoachData.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

#include "services/Controller.h"
#include "services/LogJson.h"

namespace ironlog {

namespace {
QJsonObject readObject(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
}
} // namespace

CoachData CoachData::load(const QString& dataDir) {
    CoachData out;
    const QDir dir(dataDir + "/sports");
    for (const QString& name : dir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        const QJsonObject o = readObject(dir.filePath(name));
        SportProfile p;
        p.id = toStd(o.value("id").toString());
        p.name = toStd(o.value("name").toString());
        if (p.id.empty() || p.name.empty()) continue;
        p.order = o.value("order").toInt(0);
        p.written = o.value("written").toBool(true);
        for (const QJsonValue& v : o.value("areas").toArray()) p.areas.push_back(toStd(v.toString()));
        for (const QJsonValue& v : o.value("warmup").toArray()) p.warmup.push_back(toStd(v.toString()));
        for (const QJsonValue& v : o.value("weakSpots").toArray()) {
            const QJsonArray pair = v.toArray();
            if (pair.size() == 2) p.weakSpots.emplace_back(toStd(pair[0].toString()), toStd(pair[1].toString()));
        }
        out.m_sports.push_back(std::move(p));
    }
    std::stable_sort(out.m_sports.begin(), out.m_sports.end(),
                     [](const SportProfile& a, const SportProfile& b) { return a.order < b.order; });

    const QJsonObject pre = readObject(dataDir + "/prehab.json");
    out.m_prehab.weeklyTarget = pre.value("weeklyTarget").toInt(3);
    for (const QJsonValue& v : pre.value("blocks").toArray()) {
        const QJsonObject o = v.toObject();
        prehab::BlockDef def;
        def.id = toStd(o.value("id").toString());
        def.title = toStd(o.value("title").toString());
        def.joint = toStd(o.value("joint").toString());
        def.sport = toStd(o.value("sport").toString());
        def.stage = o.value("stage").toInt(1);
        def.minutes = o.value("minutes").toInt(10);
        for (const QJsonValue& iv : o.value("items").toArray()) {
            const QJsonObject io = iv.toObject();
            prehab::Item item;
            item.exerciseId = toStd(io.value("exercise").toString());
            item.sets = io.value("sets").toInt(2);
            item.reps = io.value("reps").toInt(0);
            item.seconds = io.value("seconds").toInt(0);
            item.why = toStd(io.value("why").toString());
            if (!item.exerciseId.empty()) def.items.push_back(std::move(item));
        }
        if (!def.id.empty() && !def.items.empty()) out.m_prehab.blocks.push_back(std::move(def));
    }
    return out;
}

const CoachData& CoachData::instance() {
    static const CoachData data =
        load(Controller::instance() ? Controller::instance()->dataDir() : QStringLiteral(":/data"));
    return data;
}

const SportProfile* CoachData::sport(const std::string& id) const {
    for (const SportProfile& p : m_sports)
        if (p.id == id) return &p;
    return nullptr;
}

} // namespace ironlog
