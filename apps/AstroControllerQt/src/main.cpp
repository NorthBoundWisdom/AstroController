#include "AstroController/ConsoleUI/ConsoleAppController.h"
#include "AstroController/ConsoleUI/GeoControlsSetup.h"

#include <QtCore/QCommandLineOption>
#include <QtCore/QCommandLineParser>
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QSize>
#include <QtCore/QTimer>
#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtGui/QGuiApplication>
#include <QtGui/QIcon>
#include <QtGui/QImage>
#include <QtQml/QQmlApplicationEngine>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlError>
#include <QtQuick/QQuickWindow>

#include <cstdio>

namespace
{

bool parseSizeArg(const QString& text, QSize* out)
{
    const QStringList parts = text.trimmed().toLower().split(QLatin1Char('x'));
    if (parts.size() != 2)
    {
        return false;
    }
    bool okW = false;
    bool okH = false;
    const int w = parts[0].toInt(&okW);
    const int h = parts[1].toInt(&okH);
    if (!okW || !okH || w < 320 || h < 240 || w > 8192 || h > 8192)
    {
        return false;
    }
    *out = QSize(w, h);
    return true;
}

QFont resolvePlatformAppFont()
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
#ifdef Q_OS_MACOS
    const QStringList families = QFontDatabase::families();
    if (families.contains(QStringLiteral("PingFang SC")))
    {
        font.setFamily(QStringLiteral("PingFang SC"));
    }
    else if (families.contains(QStringLiteral(".AppleSystemUIFont")))
    {
        font.setFamily(QStringLiteral(".AppleSystemUIFont"));
    }
#endif
    font.setPixelSize(14);
    return font;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
    astro::ui::configureQtQuickStyle();

    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("NorthBoundWisdom"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("northboundwisdom.local"));
    QCoreApplication::setApplicationName(QStringLiteral("AstroController"));
    QCoreApplication::setApplicationVersion(QStringLiteral(ASTROCONTROLLER_QT_VERSION));
    QGuiApplication::setFont(resolvePlatformAppFont());
    app.setWindowIcon(QIcon(QStringLiteral(":/AstroControllerQt/resources/app-icon.png")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("AstroController Qt6 Desktop Console"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption deviceOpt(
        QStringLiteral("device"),
        QStringLiteral("Initial active hardware surface (faderport, xtouch-one, xtouch-compact, bcr2000, command8, mirabox-m18)."),
        QStringLiteral("id"),
        QStringLiteral("faderport"));
    QCommandLineOption modeOpt(
        QStringLiteral("mode"),
        QStringLiteral("Initial session mode (mock or hardware)."),
        QStringLiteral("mode"),
        QStringLiteral("mock"));
    QCommandLineOption smokeQuitOpt(
        QStringLiteral("smoke-quit"),
        QStringLiteral("Load QML, render briefly, and exit cleanly."));
    QCommandLineOption snapshotOpt(
        QStringLiteral("snapshot"),
        QStringLiteral("Render window to PNG file at <path> and exit."),
        QStringLiteral("png"));
    QCommandLineOption sizeOpt(
        QStringLiteral("size"),
        QStringLiteral("Window size WxH (default 1360x880)."),
        QStringLiteral("WxH"),
        QStringLiteral("1360x880"));
    QCommandLineOption openConnectionsOpt(
        QStringLiteral("open-connections"),
        QStringLiteral("Open the MIDI connection dialog on startup."));

    parser.addOption(deviceOpt);
    parser.addOption(modeOpt);
    parser.addOption(smokeQuitOpt);
    parser.addOption(snapshotOpt);
    parser.addOption(sizeOpt);
    parser.addOption(openConnectionsOpt);
    parser.process(app);

    QSize requestedSize(1360, 880);
    if (parser.isSet(sizeOpt) && !parseSizeArg(parser.value(sizeOpt), &requestedSize))
    {
        std::fprintf(
            stderr,
            "AstroControllerQt: invalid --size value '%s' (expected WxH, e.g. 1360x880)\n",
            parser.value(sizeOpt).toLocal8Bit().constData());
        return 2;
    }

    astro::ui::ConsoleAppController controller;
    if (parser.isSet(deviceOpt))
    {
        controller.selectDevice(parser.value(deviceOpt));
    }
    if (parser.isSet(modeOpt))
    {
        controller.setMode(parser.value(modeOpt));
    }

    QQmlApplicationEngine engine;
    bool hadQmlWarnings = false;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::warnings,
        &engine,
        [&hadQmlWarnings](const QList<QQmlError>& warnings) {
            for (const QQmlError& w : warnings)
            {
                hadQmlWarnings = true;
                std::fprintf(stderr, "[qml] %s\n", w.toString().toLocal8Bit().constData());
            }
            std::fflush(stderr);
        });

    QString geoError;
    if (!astro::ui::initializeGeoControls(
            engine,
            QUrl(QStringLiteral("qrc:/AstroControllerQt/qml/AppearancePalette.qml")),
            &geoError))
    {
        std::fprintf(
            stderr,
            "AstroControllerQt: GeoControls initialization failed: %s\n",
            geoError.toLocal8Bit().constData());
        return 1;
    }

    engine.addImportPath(QStringLiteral("qrc:/AstroControllerQt"));
    engine.rootContext()->setContextProperty(QStringLiteral("appController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/AstroControllerQt/qml/Main.qml")));

    if (engine.rootObjects().isEmpty() || hadQmlWarnings)
    {
        std::fprintf(stderr, "AstroControllerQt: failed to load Main.qml cleanly.\n");
        std::fflush(stderr);
        return 1;
    }

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if (!window)
    {
        std::fprintf(stderr, "AstroControllerQt: root object is not a QQuickWindow.\n");
        return 1;
    }

    window->resize(requestedSize);

    if (parser.isSet(openConnectionsOpt))
    {
        if (QObject* dialog = window->findChild<QObject*>(QStringLiteral("connectionDialog")))
        {
            QMetaObject::invokeMethod(dialog, "openDialog", Qt::QueuedConnection);
        }
    }

    const bool doSnapshot = parser.isSet(snapshotOpt);
    const bool doSmokeQuit = parser.isSet(smokeQuitOpt);

    if (doSnapshot)
    {
        const QString outPath = parser.value(snapshotOpt);
        bool captured = false;

        auto performCapture = [&app, &captured, &hadQmlWarnings, window, outPath]() {
            if (captured)
            {
                return;
            }
            captured = true;

            if (hadQmlWarnings)
            {
                std::fprintf(stderr, "AstroControllerQt: aborting snapshot due to QML warnings.\n");
                app.exit(1);
                return;
            }

            const QFileInfo fi(outPath);
            if (!fi.absolutePath().isEmpty())
            {
                (void)QDir().mkpath(fi.absolutePath());
            }

            const QImage img = window->grabWindow();
            if (img.isNull() || img.width() <= 0 || img.height() <= 0)
            {
                std::fprintf(stderr, "AstroControllerQt: grabWindow() returned an empty image.\n");
                app.exit(1);
                return;
            }

            if (!img.save(outPath, "PNG"))
            {
                std::fprintf(
                    stderr,
                    "AstroControllerQt: failed to save PNG snapshot to '%s'.\n",
                    outPath.toLocal8Bit().constData());
                app.exit(1);
                return;
            }

            const QFileInfo savedInfo(outPath);
            if (!savedInfo.exists() || savedInfo.size() <= 0)
            {
                std::fprintf(
                    stderr,
                    "AstroControllerQt: saved snapshot file is missing or empty.\n");
                app.exit(1);
                return;
            }

            std::fprintf(stdout, "Snapshot saved: %s\n", outPath.toLocal8Bit().constData());
            std::fflush(stdout);
            app.exit(0);
        };

        QObject::connect(
            window,
            &QQuickWindow::frameSwapped,
            &app,
            [&app, &performCapture]() {
                QTimer::singleShot(60, &app, performCapture);
            },
            Qt::QueuedConnection);

        // Fallback timer for offscreen/software backends where frameSwapped may not fire
        QTimer::singleShot(350, &app, performCapture);
    }
    else if (doSmokeQuit)
    {
        QTimer::singleShot(250, &app, [&app, &hadQmlWarnings]() {
            if (hadQmlWarnings)
            {
                app.exit(1);
            }
            else
            {
                std::fprintf(stdout, "AstroControllerQt: smoke-quit ok.\n");
                std::fflush(stdout);
                app.exit(0);
            }
        });
    }

    return app.exec();
}
