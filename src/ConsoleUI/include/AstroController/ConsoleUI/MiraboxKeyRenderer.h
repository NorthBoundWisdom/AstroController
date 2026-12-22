#pragma once

#include "AstroController/Devices/MiraboxM18/MiraboxM18Device.h"

#include <QByteArray>

namespace astro::ui
{

/// Renders a Mirabox M18 key face (background + centred label) into a square JPEG ready for
/// the BAT image command. Returns empty on encoder failure (e.g. missing qjpeg plugin).
QByteArray renderMiraboxKeyJpeg(const astro::devices::mirabox_m18::MiraboxKeyFace& face,
                                int size = astro::devices::mirabox_m18::kKeyImageSize);

} // namespace astro::ui
