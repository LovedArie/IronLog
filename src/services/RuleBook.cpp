#include "services/RuleBook.h"

#include <QDebug>
#include <algorithm>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "services/Controller.h"
#include "services/LogJson.h"

namespace ironlog {

namespace {

QJsonObject readObject(const QString& path, QStringList& errors) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        errors << QStringLiteral("%1: can't be read").arg(path);
        return {};
    }
    QJsonParseError parse;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject()) {
        errors << QStringLiteral("%1: %2").arg(path, parse.errorString());
        return {};
    }
    return doc.object();
}

std::string text(const QJsonObject& o, const char* key) { return toStd(o.value(QLatin1String(key)).toString()); }

std::vector<std::string> texts(const QJsonValue& v) {
    std::vector<std::string> out;
    for (const QJsonValue& x : v.toArray()) out.push_back(toStd(x.toString()));
    return out;
}

// False when any condition is not in the language (the rule is then dropped).
bool conditions(const QJsonObject& o, const QString& where, std::vector<rules::Condition>& out, QStringList& errors) {
    bool ok = true;
    for (const QJsonValue& v : o.value("when").toArray()) {
        std::string error;
        if (auto c = rules::parseCondition(toStd(v.toString()), &error)) out.push_back(*c);
        else { errors << QStringLiteral("%1: %2").arg(where, toQt(error)); ok = false; }
    }
    return ok;
}

} // namespace

rules::RuleSet RuleBook::load(const QString& dataDir, QStringList* errorsOut) {
    rules::RuleSet set;
    QStringList errors;
    const QString dir = dataDir + "/rules/";

    const QJsonObject gates = readObject(dir + "gates.json", errors);
    for (const QJsonValue& v : gates.value("gates").toArray()) {
        const QJsonObject o = v.toObject();
        rules::Gate g;
        g.id = text(o, "id"); g.title = text(o, "title"); g.text = text(o, "text");
        g.kind = text(o, "kind"); g.target = text(o, "target");
        const QString where = "gate " + toQt(g.id);
        if (g.id.empty()) { errors << QStringLiteral("gates.json: a gate has no id"); continue; }
        if (!conditions(o, where, g.when, errors)) continue;
        if (g.when.empty()) { errors << where + ": no conditions"; continue; }
        const bool usesGate = std::any_of(g.when.begin(), g.when.end(),
                                          [](const rules::Condition& c) { return c.stat == "gate"; });
        if (usesGate) { errors << where + ": a gate can't depend on a gate"; continue; }
        set.gates.push_back(std::move(g));
    }

    const QJsonObject triggers = readObject(dir + "triggers.json", errors);
    set.notNowDays = triggers.value("notNowDays").toInt(7);
    for (const QJsonValue& v : triggers.value("triggers").toArray()) {
        const QJsonObject o = v.toObject();
        rules::Trigger t;
        t.id = text(o, "id"); t.over = text(o, "over"); t.title = text(o, "title"); t.text = text(o, "text");
        t.accept = text(o, "accept"); t.snack = text(o, "snack"); t.source = text(o, "source");
        t.why = texts(o.value("why"));
        t.repeatDays = o.value("repeatDays").toInt(0);
        const QString where = "trigger " + toQt(t.id);
        if (t.id.empty() || t.id == rules::kTestsOfferId) { errors << QStringLiteral("triggers.json: a trigger has no usable id"); continue; }
        if (!conditions(o, where, t.when, errors)) continue;
        if (t.when.empty()) { errors << where + ": no conditions"; continue; }
        bool known = true;
        for (const rules::Condition& c : t.when)
            if (c.stat == "gate" && !set.gate(c.arg)) { errors << where + ": unknown gate " + toQt(c.arg); known = false; }
        if (!known) continue;
        for (const QJsonValue& e : o.value("effects").toArray())
            t.effects.push_back({text(e.toObject(), "key"), text(e.toObject(), "value")});
        if (t.accept.empty()) t.accept = "Add it";
        set.triggers.push_back(std::move(t));
    }

    const QJsonObject tests = readObject(dir + "goal-tests.json", errors);
    set.testEveryDays = tests.value("everyDays").toInt(28);
    set.testsWhy = texts(tests.value("why"));
    for (const QJsonValue& v : tests.value("tests").toArray()) {
        const QJsonObject o = v.toObject();
        rules::GoalTestDef t;
        t.id = text(o, "id"); t.name = text(o, "name"); t.shortName = text(o, "shortName");
        t.skill = text(o, "skill"); t.input = text(o, "input"); t.how = text(o, "how");
        t.safety = text(o, "safety"); t.unit = text(o, "unit"); t.later = text(o, "later");
        t.passText = text(o, "passText");
        t.lowerIsBetter = o.value("lowerIsBetter").toBool(false);
        t.maxSeconds = o.value("maxSeconds").toInt(60);
        t.minutes = o.value("minutes").toInt(3);
        t.passAtLeast = o.value("passAtLeast").toDouble(0.0);
        for (const QJsonValue& s : o.value("sides").toArray())
            t.sides.push_back({text(s.toObject(), "key"), text(s.toObject(), "label")});
        for (const QJsonValue& c : o.value("choices").toArray()) t.choices.push_back(c.toInt());
        const QString where = "test " + toQt(t.id);
        if (t.id.empty()) { errors << QStringLiteral("goal-tests.json: a test has no id"); continue; }
        if (t.input != "timer" && t.input != "stepper" && t.input != "choice") { errors << where + ": unknown input"; continue; }
        if (t.input == "choice" && t.choices.empty()) { errors << where + ": no choices"; continue; }
        if (!conditions(o, where, t.when, errors)) continue;
        set.tests.push_back(std::move(t));
    }

    if (errorsOut) *errorsOut = errors;
    return set;
}

const rules::RuleSet& RuleBook::instance() {
    static const rules::RuleSet set = [] {
        QStringList errors;
        rules::RuleSet s = load(Controller::instance() ? Controller::instance()->dataDir() : QStringLiteral(":/data"), &errors);
        for (const QString& e : errors) qWarning().noquote() << "rules:" << e;
        return s;
    }();
    return set;
}

} // namespace ironlog
