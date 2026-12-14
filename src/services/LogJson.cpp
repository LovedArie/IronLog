#include "services/LogJson.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>

namespace ironlog {

namespace {

// ---- small helpers ---------------------------------------------------------

QString iso(Date d) { return toQt(d.toIso()); }
bool readDate(const QJsonObject& o, const char* key, Date& out) {
    const auto d = Date::fromIso(toStd(o.value(QLatin1String(key)).toString()));
    if (!d) return false;
    out = *d;
    return true;
}
QString str(const QJsonObject& o, const char* key) { return o.value(QLatin1String(key)).toString(); }
std::string sstr(const QJsonObject& o, const char* key) { return toStd(str(o, key)); }

QJsonArray strings(const std::vector<std::string>& v) {
    QJsonArray a;
    for (const std::string& s : v) a.append(toQt(s));
    return a;
}
std::vector<std::string> strings(const QJsonValue& v) {
    std::vector<std::string> out;
    for (const QJsonValue& x : v.toArray()) out.push_back(toStd(x.toString()));
    return out;
}
QJsonArray ints(const std::vector<int>& v) {
    QJsonArray a;
    for (int i : v) a.append(i);
    return a;
}
std::vector<int> ints(const QJsonValue& v) {
    std::vector<int> out;
    for (const QJsonValue& x : v.toArray()) out.push_back(x.toInt());
    return out;
}

QJsonObject meta(const Meta& m) {
    QJsonObject o{{"id", toQt(m.id)}, {"updatedAt", static_cast<double>(m.updatedAt)}};
    if (m.deleted) o["deleted"] = true;
    return o;
}
bool readMeta(const QJsonObject& o, Meta& m) {
    m.id = sstr(o, "id");
    m.updatedAt = static_cast<long long>(o.value("updatedAt").toDouble());
    m.deleted = o.value("deleted").toBool(false);
    return !m.id.empty();
}

// ---- one write + one read function per record type ------------------------

QJsonObject w(const Session& r) {
    QJsonObject o = meta(r);
    o["date"] = iso(r.date); o["minute"] = r.minute; o["title"] = toQt(r.title); o["kind"] = toQt(r.kind);
    o["minutes"] = r.minutes; o["situation"] = toQt(r.situation); o["place"] = toQt(r.place);
    return o;
}
bool r(const QJsonObject& o, Session& x) {
    if (!readMeta(o, x) || !readDate(o, "date", x.date)) return false;
    x.minute = o.value("minute").toInt(); x.title = sstr(o, "title"); x.kind = sstr(o, "kind");
    x.minutes = o.value("minutes").toInt(); x.situation = sstr(o, "situation"); x.place = sstr(o, "place");
    return true;
}

QJsonObject w(const StrengthSet& s) {
    QJsonObject o = meta(s);
    o["date"] = iso(s.date); o["minute"] = s.minute; o["session"] = toQt(s.sessionId);
    o["exercise"] = toQt(s.exerciseId); o["weight"] = s.weight; o["unit"] = toString(s.unit);
    if (s.reps) o["reps"] = s.reps;
    if (s.seconds) o["seconds"] = s.seconds;
    if (s.rir >= 0) o["rir"] = s.rir;
    if (s.type != "working") o["type"] = toQt(s.type);
    if (!s.note.empty()) o["note"] = toQt(s.note);
    return o;
}
bool r(const QJsonObject& o, StrengthSet& s) {
    if (!readMeta(o, s) || !readDate(o, "date", s.date)) return false;
    s.minute = o.value("minute").toInt(); s.sessionId = sstr(o, "session"); s.exerciseId = sstr(o, "exercise");
    s.weight = o.value("weight").toDouble(-1.0);
    s.reps = o.value("reps").toInt(0); s.seconds = o.value("seconds").toInt(0);
    s.rir = o.value("rir").toInt(-1); s.type = toStd(o.value("type").toString("working")); s.note = sstr(o, "note");
    // The SetEntry invariant from v0.1 (ADR-003), now checked at the file border.
    if (s.exerciseId.empty() || !unitFromString(sstr(o, "unit"), s.unit)) return false;
    if (s.weight < 0 || s.weight > 2500) return false;
    if (s.reps < 0 || s.reps > 1000 || s.seconds < 0 || s.seconds > 36000) return false;
    return s.reps > 0 || s.seconds > 0;
}

QJsonObject w(const CardioEntry& c) {
    QJsonObject o = meta(c);
    o["date"] = iso(c.date); o["minute"] = c.minute; o["session"] = toQt(c.sessionId); o["kind"] = toQt(c.kind);
    o["minutes"] = c.minutes; o["speedKmh"] = c.speedKmh; o["incline"] = c.incline; o["zone"] = toQt(c.zone);
    if (!c.feel.empty()) o["feel"] = toQt(c.feel);
    return o;
}
bool r(const QJsonObject& o, CardioEntry& c) {
    if (!readMeta(o, c) || !readDate(o, "date", c.date)) return false;
    c.minute = o.value("minute").toInt(); c.sessionId = sstr(o, "session"); c.kind = sstr(o, "kind");
    c.minutes = o.value("minutes").toInt(); c.speedKmh = o.value("speedKmh").toDouble();
    c.incline = o.value("incline").toDouble(); c.zone = sstr(o, "zone"); c.feel = sstr(o, "feel");
    return c.minutes > 0 && c.minutes <= 1440;
}

QJsonObject w(const MobilityEntry& m) {
    QJsonObject o = meta(m);
    o["date"] = iso(m.date); o["minute"] = m.minute; o["routine"] = toQt(m.routineId); o["minutes"] = m.minutes;
    QJsonObject holds;
    for (const auto& kv : m.holds) holds[toQt(kv.first)] = kv.second;
    if (!holds.isEmpty()) o["holds"] = holds;
    if (m.reachRight >= 0) o["reachRight"] = m.reachRight;
    if (m.reachLeft >= 0) o["reachLeft"] = m.reachLeft;
    return o;
}
bool r(const QJsonObject& o, MobilityEntry& m) {
    if (!readMeta(o, m) || !readDate(o, "date", m.date)) return false;
    m.minute = o.value("minute").toInt(); m.routineId = sstr(o, "routine"); m.minutes = o.value("minutes").toInt();
    const QJsonObject holds = o.value("holds").toObject();
    for (auto it = holds.begin(); it != holds.end(); ++it) m.holds[toStd(it.key())] = it.value().toInt();
    m.reachRight = o.value("reachRight").toInt(-1); m.reachLeft = o.value("reachLeft").toInt(-1);
    return m.minutes >= 0;
}

QJsonObject w(const BodyCheckIn& c) {
    QJsonObject o = meta(c);
    o["date"] = iso(c.date); o["bodyweight"] = c.bodyweight; o["unit"] = toString(c.unit); o["waistCm"] = c.waistCm;
    return o;
}
bool r(const QJsonObject& o, BodyCheckIn& c) {
    if (!readMeta(o, c) || !readDate(o, "date", c.date)) return false;
    c.bodyweight = o.value("bodyweight").toDouble(); c.waistCm = o.value("waistCm").toDouble();
    return unitFromString(sstr(o, "unit"), c.unit) && c.bodyweight > 0;
}

QJsonObject w(const ProgressPhoto& p) {
    QJsonObject o = meta(p);
    o["date"] = iso(p.date); o["pose"] = toQt(p.pose); o["file"] = toQt(p.fileRef);
    o["preview"] = toQt(p.previewRef); o["checkIn"] = toQt(p.checkInId);
    return o;
}
bool r(const QJsonObject& o, ProgressPhoto& p) {
    if (!readMeta(o, p) || !readDate(o, "date", p.date)) return false;
    p.pose = sstr(o, "pose"); p.fileRef = sstr(o, "file"); p.previewRef = sstr(o, "preview"); p.checkInId = sstr(o, "checkIn");
    return true;
}

QJsonObject w(const SessionReview& v) {
    QJsonObject o = meta(v);
    o["date"] = iso(v.date); o["session"] = toQt(v.sessionId); o["overall"] = toQt(v.overall);
    o["energy"] = toQt(v.energy); o["joints"] = toQt(v.joints); o["note"] = toQt(v.note);
    o["prefilled"] = strings(v.prefilled);
    return o;
}
bool r(const QJsonObject& o, SessionReview& v) {
    if (!readMeta(o, v) || !readDate(o, "date", v.date)) return false;
    v.sessionId = sstr(o, "session"); v.overall = sstr(o, "overall"); v.energy = sstr(o, "energy");
    v.joints = sstr(o, "joints"); v.note = sstr(o, "note"); v.prefilled = strings(o.value("prefilled"));
    return true;
}

QJsonObject w(const GameModeChange& g) {
    QJsonObject o = meta(g);
    o["date"] = iso(g.date); o["on"] = g.on;
    return o;
}
bool r(const QJsonObject& o, GameModeChange& g) {
    if (!readMeta(o, g) || !readDate(o, "date", g.date)) return false;
    g.on = o.value("on").toBool(true);
    return true;
}

QJsonObject w(const PausePeriod& p) {
    QJsonObject o = meta(p);
    o["start"] = iso(p.start); o["end"] = iso(p.end); o["reason"] = toQt(p.reason);
    return o;
}
bool r(const QJsonObject& o, PausePeriod& p) {
    if (!readMeta(o, p) || !readDate(o, "start", p.start) || !readDate(o, "end", p.end)) return false;
    p.reason = sstr(o, "reason");
    return p.end >= p.start;
}

QJsonObject w(const RestTokenUse& t) {
    QJsonObject o = meta(t);
    o["week"] = iso(t.week);
    return o;
}
bool r(const QJsonObject& o, RestTokenUse& t) { return readMeta(o, t) && readDate(o, "week", t.week); }

QJsonObject w(const UserReward& u) {
    QJsonObject o = meta(u);
    o["text"] = toQt(u.text); o["since"] = iso(u.since);
    return o;
}
bool r(const QJsonObject& o, UserReward& u) {
    if (!readMeta(o, u) || !readDate(o, "since", u.since)) return false;
    u.text = sstr(o, "text");
    return true;
}

QJsonObject w(const Limitation& l) {
    QJsonObject o = meta(l);
    o["joint"] = toString(l.joint); o["side"] = toString(l.side); o["stage"] = l.stage;
    o["since"] = iso(l.since); o["note"] = toQt(l.note);
    return o;
}
bool r(const QJsonObject& o, Limitation& l) {
    if (!readMeta(o, l) || !readDate(o, "since", l.since)) return false;
    l.stage = o.value("stage").toInt(1); l.note = sstr(o, "note");
    return jointFromString(sstr(o, "joint"), l.joint) && sideFromString(sstr(o, "side"), l.side)
        && l.stage >= 1 && l.stage <= 4;
}

QJsonObject w(const PainReport& p) {
    QJsonObject o = meta(p);
    o["date"] = iso(p.date); o["minute"] = p.minute; o["kind"] = toString(p.kind);
    o["joint"] = toString(p.joint); o["side"] = toString(p.side); o["level"] = p.level;
    if (!p.exerciseId.empty()) o["exercise"] = toQt(p.exerciseId);
    if (!p.flags.empty()) o["flags"] = strings(p.flags);
    return o;
}
bool r(const QJsonObject& o, PainReport& p) {
    if (!readMeta(o, p) || !readDate(o, "date", p.date)) return false;
    p.minute = o.value("minute").toInt(); p.level = o.value("level").toInt(-1);
    p.exerciseId = sstr(o, "exercise"); p.flags = strings(o.value("flags"));
    return painKindFromString(sstr(o, "kind"), p.kind) && jointFromString(sstr(o, "joint"), p.joint)
        && sideFromString(sstr(o, "side"), p.side) && p.level >= 0 && p.level <= 10;
}

QJsonObject w(const GoalTest& g) {
    QJsonObject o = meta(g);
    o["date"] = iso(g.date); o["test"] = toQt(g.testId); o["value"] = g.value; o["unit"] = toQt(g.unit);
    return o;
}
bool r(const QJsonObject& o, GoalTest& g) {
    if (!readMeta(o, g) || !readDate(o, "date", g.date)) return false;
    g.testId = sstr(o, "test"); g.value = o.value("value").toDouble(); g.unit = sstr(o, "unit");
    return !g.testId.empty();
}

QJsonObject w(const TriggerResponse& t) {
    QJsonObject o = meta(t);
    o["date"] = iso(t.date); o["trigger"] = toQt(t.triggerId); o["accepted"] = t.accepted;
    return o;
}
bool r(const QJsonObject& o, TriggerResponse& t) {
    if (!readMeta(o, t) || !readDate(o, "date", t.date)) return false;
    t.triggerId = sstr(o, "trigger"); t.accepted = o.value("accepted").toBool();
    return !t.triggerId.empty();
}

template <typename T>
QJsonArray writeAll(const std::vector<T>& v) {
    QJsonArray a;
    for (const T& x : v) a.append(w(x));
    return a;
}
template <typename T>
void readAll(const QJsonObject& root, const char* key, std::vector<T>& out, int& skipped) {
    QSet<QString> seen;
    for (const QJsonValue& v : root.value(QLatin1String(key)).toArray()) {
        T x;
        const QString id = v.toObject().value("id").toString();
        if (r(v.toObject(), x) && !seen.contains(id)) { out.push_back(std::move(x)); seen.insert(id); }
        else ++skipped;
    }
}

QJsonObject writeProfile(const Profile& p) {
    QJsonObject equipment;
    for (const auto& kv : p.equipment) {
        QJsonArray db;
        for (double d : kv.second.dumbbells) db.append(d);
        equipment[toQt(kv.first)] = QJsonObject{{"dumbbells", db}, {"other", strings(kv.second.other)}};
    }
    QJsonObject kv;
    for (const auto& e : p.kv) kv[toQt(e.first)] = toQt(e.second);
    return QJsonObject{
        {"updatedAt", static_cast<double>(p.updatedAt)}, {"onboarded", p.onboarded},
        {"goalProgram", toQt(p.goalProgram)}, {"units", toString(p.units)}, {"days", ints(p.days)},
        {"equipment", equipment}, {"smallSpace", p.smallSpace}, {"quietOnly", p.quietOnly},
        {"sport", toQt(p.sport)}, {"sportDays", ints(p.sportDays)}, {"lastTrained", toQt(p.lastTrained)},
        {"rampStart", p.rampStart.year > 1970 ? iso(p.rampStart) : QString()}, {"kv", kv},
    };
}

void readProfile(const QJsonObject& o, Profile& p) {
    p.updatedAt = static_cast<long long>(o.value("updatedAt").toDouble());
    p.onboarded = o.value("onboarded").toBool();
    p.goalProgram = toStd(o.value("goalProgram").toString("general"));
    unitFromString(sstr(o, "units"), p.units);
    p.days = ints(o.value("days"));
    const QJsonObject eq = o.value("equipment").toObject();
    for (auto it = eq.begin(); it != eq.end(); ++it) {
        Kit kit;
        for (const QJsonValue& d : it.value().toObject().value("dumbbells").toArray()) kit.dumbbells.push_back(d.toDouble());
        kit.other = strings(it.value().toObject().value("other"));
        p.equipment[toStd(it.key())] = kit;
    }
    p.smallSpace = o.value("smallSpace").toBool(); p.quietOnly = o.value("quietOnly").toBool();
    p.sport = sstr(o, "sport"); p.sportDays = ints(o.value("sportDays"));
    p.lastTrained = toStd(o.value("lastTrained").toString("month"));
    readDate(o, "rampStart", p.rampStart);
    const QJsonObject kv = o.value("kv").toObject();
    for (auto it = kv.begin(); it != kv.end(); ++it) p.kv[toStd(it.key())] = toStd(it.value().toString());
}

// ---- v1 → v2 (ADR-010): ids, name → exercise id, unit = kg -----------------

std::string slug(const QString& name) {
    QString s;
    for (QChar c : name.toLower())
        if (c.isLetterOrNumber()) s += c;
    return toStd(s.isEmpty() ? QStringLiteral("exercise") : s);
}

void migrateV1(const QJsonObject& root, const Catalog& catalog, ParseResult& out) {
    int n = 0;
    for (const QJsonValue& wv : root.value("workouts").toArray()) {
        const QJsonObject wo = wv.toObject();
        Date date;
        if (!readDate(wo, "date", date)) { ++out.skippedItems; continue; }
        const long long stamp = date.toDayNumber() * 86400000LL;
        Session session;
        session.id = "v1-" + std::to_string(++n);
        session.updatedAt = stamp;
        session.date = date; session.minute = 12 * 60; session.title = "Workout"; session.kind = "strength";
        int kept = 0;
        for (const QJsonValue& sv : wo.value("sets").toArray()) {
            const QJsonObject so = sv.toObject();
            const QString name = so.value("exercise").toString().trimmed();
            StrengthSet s;
            s.id = "v1-" + std::to_string(++n);
            s.updatedAt = stamp;
            s.date = date; s.minute = 12 * 60 + kept; s.sessionId = session.id;
            s.weight = so.value("kg").toDouble(-1.0); s.unit = Unit::Kg; s.reps = so.value("reps").toInt(0);
            if (name.isEmpty() || s.weight < 0 || s.weight > 1000 || s.reps < 1 || s.reps > 100) {
                ++out.skippedItems;
                continue;
            }
            const Exercise* e = catalog.exerciseByName(toStd(name));
            s.exerciseId = e ? e->id : slug(name);
            out.log.sets.push_back(s);
            ++kept;
        }
        if (kept) out.log.sessions.push_back(session);
    }
    out.migratedFromV1 = true;
}

QJsonObject readObject(const QString& path, QString* error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Can't open %1").arg(path);
        return {};
    }
    QJsonParseError pe{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) *error = QStringLiteral("%1: %2").arg(path, pe.errorString());
        return {};
    }
    return doc.object();
}

} // namespace

QByteArray logToJson(const Log& log) {
    const QJsonObject root{
        {"schemaVersion", kSchemaVersion},
        {"profile", writeProfile(log.profile)},
        {"sessions", writeAll(log.sessions)},
        {"sets", writeAll(log.sets)},
        {"cardio", writeAll(log.cardio)},
        {"mobility", writeAll(log.mobility)},
        {"checkIns", writeAll(log.checkIns)},
        {"photos", writeAll(log.photos)},
        {"reviews", writeAll(log.reviews)},
        {"gameModes", writeAll(log.gameModes)},
        {"pauses", writeAll(log.pauses)},
        {"tokenUses", writeAll(log.tokenUses)},
        {"rewards", writeAll(log.rewards)},
        {"limitations", writeAll(log.limitations)},
        {"pain", writeAll(log.pain)},
        {"goalTests", writeAll(log.goalTests)},
        {"triggers", writeAll(log.triggers)},
    };
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

ParseResult logFromJson(const QByteArray& bytes, const Catalog& catalog) {
    ParseResult out;
    QJsonParseError pe{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        out.error = QStringLiteral("Not valid JSON (%1 at byte %2).").arg(pe.errorString()).arg(pe.offset);
        return out;
    }
    const QJsonObject root = doc.object();
    const int version = root.value("schemaVersion").toInt(-1);
    if (version < 1 || version > kSchemaVersion) {
        out.error = version > kSchemaVersion
            ? QStringLiteral("File was written by a newer IronLog (schema %1).").arg(version)
            : QStringLiteral("Missing or invalid schemaVersion.");
        return out;
    }
    out.status = ParseResult::Status::Ok;
    if (version == 1) {
        migrateV1(root, catalog, out);
        return out;
    }

    Log& log = out.log;
    int& skipped = out.skippedItems;
    readProfile(root.value("profile").toObject(), log.profile);
    readAll(root, "sessions", log.sessions, skipped);
    readAll(root, "sets", log.sets, skipped);
    readAll(root, "cardio", log.cardio, skipped);
    readAll(root, "mobility", log.mobility, skipped);
    readAll(root, "checkIns", log.checkIns, skipped);
    readAll(root, "photos", log.photos, skipped);
    readAll(root, "reviews", log.reviews, skipped);
    readAll(root, "gameModes", log.gameModes, skipped);
    readAll(root, "pauses", log.pauses, skipped);
    readAll(root, "tokenUses", log.tokenUses, skipped);
    readAll(root, "rewards", log.rewards, skipped);
    readAll(root, "limitations", log.limitations, skipped);
    readAll(root, "pain", log.pain, skipped);
    readAll(root, "goalTests", log.goalTests, skipped);
    readAll(root, "triggers", log.triggers, skipped);
    return out;
}

bool loadCatalog(Catalog& out, const QString& dataDir, const QString& pictureIndexPath, QString* error) {
    const QJsonObject ex = readObject(dataDir + "/exercises.json", error);
    const QJsonObject st = readObject(dataDir + "/stretches.json", error);
    if (ex.isEmpty() || st.isEmpty()) return false;

    // Which exercises have a how-to picture / a muscle diagram (ADR-025).
    QSet<QString> withPicture, withDiagram;
    if (!pictureIndexPath.isEmpty()) {
        for (const QJsonValue& v : readObject(pictureIndexPath, nullptr).value("exercises").toArray()) {
            const QJsonObject o = v.toObject();
            if (!o.value("how").toString().isEmpty()) withPicture.insert(o.value("id").toString());
            if (!o.value("muscles").toString().isEmpty()) withDiagram.insert(o.value("id").toString());
        }
    }

    out = Catalog{};
    for (const QJsonValue& v : ex.value("exercises").toArray()) {
        const QJsonObject o = v.toObject();
        Exercise e;
        e.id = sstr(o, "id"); e.name = sstr(o, "name");
        if (e.id.empty() || e.name.empty()) continue;
        e.kind = toStd(o.value("kind").toString("reps")); e.pattern = sstr(o, "pattern");
        e.compound = o.value("compound").toBool();
        skillFromString(sstr(o, "skill"), e.skill);
        e.mainMuscles = strings(o.value("main")); e.helperMuscles = strings(o.value("helpers"));
        for (const QJsonValue& g : o.value("equipment").toArray()) e.equipment.push_back(strings(g));
        const QJsonObject stress = o.value("stress").toObject();
        for (auto it = stress.begin(); it != stress.end(); ++it) {
            Joint j;
            if (jointFromString(toStd(it.key()), j)) e.stress[static_cast<std::size_t>(j)] = it.value().toInt();
        }
        for (const std::string& f : strings(o.value("flags"))) {
            if (f == "kneeling") e.kneeling = true;
            else if (f == "impact") e.impact = true;
            else if (f == "deepBend") e.deepBend = true;
            else if (f == "overhead") e.overhead = true;
        }
        e.quiet = o.value("quiet").toBool(true);
        e.sets = o.value("sets").toInt(3);
        const QJsonArray reps = o.value("reps").toArray();
        if (reps.size() == 2) { e.repsLow = reps[0].toInt(); e.repsHigh = reps[1].toInt(); }
        e.seconds = o.value("seconds").toInt();
        e.startWeightLb = o.value("startWeightLb").toDouble();
        e.cues = strings(o.value("cues")); e.alts = strings(o.value("alts")); e.why = sstr(o, "why");
        for (const QJsonValue& fv : o.value("form").toArray()) {
            const QJsonObject fo = fv.toObject();
            FormPoint p;
            p.part = sstr(fo, "part"); p.text = sstr(fo, "do"); p.avoid = sstr(fo, "avoid");
            const QJsonArray at = fo.value("at").toArray();
            if (at.size() == 2) { p.x = at[0].toDouble() / 100.0; p.y = at[1].toDouble() / 100.0; }
            const QJsonArray atW = fo.value("atWoman").toArray();
            p.xWoman = atW.size() == 2 ? atW[0].toDouble() / 100.0 : p.x;
            p.yWoman = atW.size() == 2 ? atW[1].toDouble() / 100.0 : p.y;
            if (!p.part.empty() && !p.text.empty()) e.form.push_back(std::move(p));
        }
        e.feel = strings(o.value("feel"));
        for (const QJsonValue& nv : o.value("notFeel").toArray()) {
            const QJsonObject no = nv.toObject();
            FeelWarning w{sstr(no, "what"), sstr(no, "fix")};
            if (!w.what.empty()) e.notFeel.push_back(std::move(w));
        }
        e.effectiveness = o.value("effectiveness").toInt(2); e.sportTransfer = o.value("sportTransfer").toInt(1);
        e.hasPicture = withPicture.contains(toQt(e.id)); e.hasDiagram = withDiagram.contains(toQt(e.id));
        out.exercises.push_back(std::move(e));
    }
    for (const QJsonValue& v : st.value("stretches").toArray()) {
        const QJsonObject o = v.toObject();
        Stretch s;
        s.id = sstr(o, "id"); s.name = sstr(o, "name"); s.area = sstr(o, "area"); s.how = sstr(o, "how");
        s.sides = strings(o.value("sides")); s.reps = sstr(o, "reps");
        s.tight = o.value("tight").toBool(); s.kneeling = o.value("kneeling").toBool();
        s.picture = sstr(o, "picture");
        if (!s.id.empty()) out.stretches.push_back(std::move(s));
    }
    for (const QJsonValue& v : st.value("routines").toArray()) {
        const QJsonObject o = v.toObject();
        Routine rt;
        rt.id = sstr(o, "id"); rt.title = sstr(o, "title"); rt.stretchIds = strings(o.value("stretches"));
        rt.defaultHold = o.value("defaultHold").toInt(30);
        if (!rt.id.empty()) out.routines.push_back(std::move(rt));
    }
    return !out.exercises.empty();
}

} // namespace ironlog
