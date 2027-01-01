// poe2-mobalytics — Path of Exile 2 on Mobalytics, themed with Omarchy.

#include <QGuiApplication>
#include <QIcon>
#include <QKeySequence>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTimer>
#include <QUrl>
#include <QtWebEngineQuick/QQuickWebEngineProfile>
#include <QtWebEngineQuick/QtWebEngineQuick>

#include "adblocker.h"
#include "backend.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    const bool webEngineEnabled = qEnvironmentVariableIsEmpty("POE2_NO_WEBENGINE");
    if (webEngineEnabled)
        QtWebEngineQuick::initialize();

    QGuiApplication app(argc, argv);
    app.setApplicationName("poe2-mobalytics");
    app.setApplicationVersion("0.1.3");

    // Matches the window to poe2-mobalytics.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon. The compiled-in copy covers
    // a run from build/, and needs qt6-svg's icon engine.
    app.setDesktopFileName("poe2-mobalytics");
    app.setWindowIcon(QIcon::fromTheme("poe2-mobalytics", QIcon(":/poe2-mobalytics.svg")));

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    const QString initialArg = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString();
    Backend backend({}, webEngineEnabled, initialArg);

    auto applyColorScheme = [&app, &theme, &backend] {
        if (auto *hints = app.styleHints()) {
            hints->setColorScheme(backend.syncColorScheme()
                                      ? (theme.light() ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark)
                                      : Qt::ColorScheme::Unknown);
        }
    };
    QObject::connect(&theme, &Theme::changed, &app, applyColorScheme);
    QObject::connect(&backend, &Backend::syncColorSchemeChanged, &app, applyColorScheme);
    applyColorScheme();

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &backend, &Backend::retranslate);
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);

    // Construct the persistent profile in C++ with its storage name up front so
    // it starts disk-backed with zero QML deprecation warnings or races.
    QQuickWebEngineProfile *webProfile = nullptr;
    if (webEngineEnabled) {
        webProfile = new QQuickWebEngineProfile(QStringLiteral("poe2-mobalytics"), &app);
        webProfile->setPersistentStoragePath(backend.storageDir());
        webProfile->setCachePath(backend.cacheDir());
        webProfile->setPersistentCookiesPolicy(QQuickWebEngineProfile::AllowPersistentCookies);
        webProfile->setHttpAcceptLanguage(translator.language());
        auto *adBlocker = new AdBlocker(backend.adBlockEnabled(), webProfile);
        webProfile->setUrlRequestInterceptor(adBlocker);
        QObject::connect(&backend, &Backend::adBlockEnabledChanged, adBlocker, [adBlocker, &backend] {
            adBlocker->setEnabled(backend.adBlockEnabled());
        });
        QObject::connect(&translator, &Translator::changed, webProfile, [webProfile, &translator] {
            webProfile->setHttpAcceptLanguage(translator.language());
        });
    }
    engine.rootContext()->setContextProperty("webProfile", webProfile);

    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    // `omarchy agent look app` runs the app offscreen with these set, to see
    // the window without a display: size it to OMARCHY_LOOK_SIZE when given,
    // press the keys in OMARCHY_LOOK_KEYS through the window's Shortcuts,
    // save it once it has settled, and quit.
    if (const QString shot = qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT"); !shot.isEmpty()) {
        const QStringList size = qEnvironmentVariable("OMARCHY_LOOK_SIZE").split('x');
        if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()); window && size.size() == 2)
            window->resize(size[0].toInt(), size[1].toInt());
        const QStringList keys = qEnvironmentVariable("OMARCHY_LOOK_KEYS").split(' ', Qt::SkipEmptyParts);
        for (int i = 0; i < keys.size(); ++i) {
            QTimer::singleShot(800 + i * 300, &app, [&engine, key = QKeySequence(keys[i])] {
                for (QObject *shortcut : engine.rootObjects().constFirst()->findChildren<QObject *>()) {
                    if (qstrcmp(shortcut->metaObject()->className(), "QQuickShortcut") == 0
                        && shortcut->property("enabled").toBool()
                        && QKeySequence(shortcut->property("sequence").toString()) == key) {
                        QMetaObject::invokeMethod(shortcut, "activated");
                        break;
                    }
                }
            });
        }
        const int delay = qEnvironmentVariableIsSet("OMARCHY_LOOK_DELAY_MS") ? qEnvironmentVariableIntValue("OMARCHY_LOOK_DELAY_MS") : 1500;
        QTimer::singleShot(800 + keys.size() * 300 + delay, &app, [&engine, shot] {
            if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
                window->grabWindow().save(shot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
