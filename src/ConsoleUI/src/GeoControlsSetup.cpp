#include "AstroController/ConsoleUI/GeoControlsSetup.h"

#include <QtCore/QResource>
#include <QtCore/QVariant>
#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuickControls2/QQuickStyle>

#include <mutex>

extern void qml_register_types_GeoControls();
extern void qml_register_types_GeoControls_AppShell();

static void initGeoControlsStaticResources()
{
    Q_INIT_RESOURCE(icons);
    Q_INIT_RESOURCE(qmake_GeoControls);
    Q_INIT_RESOURCE(GeoControlsControls_raw_qml_0);
    Q_INIT_RESOURCE(qmake_GeoControls_AppShell);
    Q_INIT_RESOURCE(GeoControlsAppShell_raw_qml_0);
    qml_register_types_GeoControls();
    qml_register_types_GeoControls_AppShell();
}

namespace
{

QFont resolveAppFont()
{
    QFont font = QGuiApplication::font();
#ifdef Q_OS_MACOS
    const QStringList families = QFontDatabase::families();
    if (font.family() == QStringLiteral("Sans Serif")
        && families.contains(QStringLiteral("PingFang SC")))
    {
        font.setFamily(QStringLiteral("PingFang SC"));
    }
    else if (font.family().isEmpty() && families.contains(QStringLiteral(".AppleSystemUIFont")))
    {
        font.setFamily(QStringLiteral(".AppleSystemUIFont"));
    }
#endif
    if (font.pixelSize() <= 0 && font.pointSize() <= 0)
    {
        font.setPixelSize(13);
    }
    return font;
}

QFont resolveMonoFont()
{
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
#ifdef Q_OS_MACOS
    const QStringList families = QFontDatabase::families();
    if (families.contains(QStringLiteral("Menlo")))
    {
        mono.setFamily(QStringLiteral("Menlo"));
    }
    else if (families.contains(QStringLiteral("SF Mono")))
    {
        mono.setFamily(QStringLiteral("SF Mono"));
    }
#endif
    if (mono.pixelSize() <= 0 && mono.pointSize() <= 0)
    {
        mono.setPixelSize(12);
    }
    return mono;
}

} // namespace

namespace astro::ui
{

void configureQtQuickStyle()
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
}

void registerGeoControlsResources()
{
    static std::once_flag onceFlag;
    std::call_once(onceFlag, initGeoControlsStaticResources);
}

bool initializeGeoControls(QQmlEngine& engine, const QUrl& paletteUrl, QString* errorOut)
{
    registerGeoControlsResources();
    engine.addImportPath(QStringLiteral("qrc:/"));

    QObject* theme = engine.singletonInstance<QObject*>("GeoControls", "Theme");
    if (!theme)
    {
        if (errorOut)
        {
            *errorOut = QStringLiteral("Failed to resolve GeoControls Theme singleton.");
        }
        return false;
    }

    QQmlComponent paletteComponent(&engine, paletteUrl);
    QObject* helper = paletteComponent.create();
    if (!helper)
    {
        if (errorOut)
        {
            *errorOut = QStringLiteral("Failed to instantiate appearance palette (%1): %2")
                            .arg(paletteUrl.toString(), paletteComponent.errorString());
        }
        return false;
    }
    helper->setParent(&engine);

    const QFont appFont = resolveAppFont();
    const QFont monoFont = resolveMonoFont();

    const bool okHelper = theme->setProperty("helper", QVariant::fromValue(helper));
    const bool okAppFont = theme->setProperty("appFont", appFont);
    const bool okMonoFont = theme->setProperty("monoFont", monoFont);

    if (!okHelper || !okAppFont || !okMonoFont)
    {
        if (errorOut)
        {
            *errorOut = QStringLiteral("Failed to assign GeoControls Theme properties.");
        }
        return false;
    }

    return true;
}

} // namespace astro::ui
