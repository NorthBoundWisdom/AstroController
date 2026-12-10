#pragma once

#include <QString>
#include <QUrl>

class QQmlEngine;

namespace astro::ui
{

/// Configures the Qt Quick Controls style to "Basic" BEFORE QGuiApplication is constructed.
/// Required so GeoControls custom styling renders consistently on macOS, Windows, and Linux.
void configureQtQuickStyle();

/// Registers static GeoControls QRC resources and QML type factories once per process.
void registerGeoControlsResources();

/// Initializes GeoControls on the given QQmlEngine: registers static resources/types,
/// adds the qrc:/ import path, instantiates AppearancePalette.qml, and assigns Theme.helper
/// plus platform-tuned application and monospace fonts.
bool initializeGeoControls(
    QQmlEngine& engine,
    const QUrl& paletteUrl = QUrl(QStringLiteral("qrc:/AstroControllerQt/qml/AppearancePalette.qml")),
    QString* errorOut = nullptr);

} // namespace astro::ui
