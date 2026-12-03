#pragma once
// Prefs — settings that belong to THIS device (theme, sounds…), not to the
// synced log. QML singleton: `Prefs.theme`, `Prefs.reduceMotion = true`.

#include <QObject>
#include <QQmlEngine>
#include <QSettings>
#include <memory>

class Prefs : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY changed)          // system | light | dark
    Q_PROPERTY(bool reduceMotion READ reduceMotion WRITE setReduceMotion NOTIFY changed)
    Q_PROPERTY(bool sounds READ sounds WRITE setSounds NOTIFY changed)
    Q_PROPERTY(bool vibration READ vibration WRITE setVibration NOTIFY changed)
    Q_PROPERTY(bool keepAwake READ keepAwake WRITE setKeepAwake NOTIFY changed)
    Q_PROPERTY(QString picChar READ picChar WRITE setPicChar NOTIFY changed)    // man | woman (ADR-032)
public:
    explicit Prefs(QObject* parent = nullptr);
    static Prefs* instance();
    static Prefs* create(QQmlEngine*, QJSEngine*);
    // Where the settings file lives; call before the first use (main.cpp).
    static void setFile(const QString& iniPath);

    QString theme() const { return get("theme", "system").toString(); }
    void setTheme(const QString& v) { set("theme", v); }
    bool reduceMotion() const { return get("reduceMotion", false).toBool(); }
    void setReduceMotion(bool v) { set("reduceMotion", v); }
    bool sounds() const { return get("sounds", true).toBool(); }
    void setSounds(bool v) { set("sounds", v); }
    bool vibration() const { return get("vibration", true).toBool(); }
    void setVibration(bool v) { set("vibration", v); }
    bool keepAwake() const { return get("keepAwake", true).toBool(); }
    void setKeepAwake(bool v) { set("keepAwake", v); }
    QString picChar() const { return get("picChar", "man").toString(); }
    void setPicChar(const QString& v) { set("picChar", v); }

    // Any other device-local value a screen wants to remember.
    Q_INVOKABLE QVariant get(const QString& key, const QVariant& fallback = {}) const;
    Q_INVOKABLE void set(const QString& key, const QVariant& value);

signals:
    void changed();

private:
    std::unique_ptr<QSettings> m_settings;
};
