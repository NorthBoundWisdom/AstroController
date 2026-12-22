#pragma once

#include "AstroController/Devices/MiraboxM18/MiraboxM18Device.h"

#include <QByteArray>

namespace astro::ui
{

/// Renders a Mirabox M18 key face into a square JPEG ready for the BAT image command.
/// When `active` is true, renders the high-contrast toggled/ON appearance so pressing a
/// physical key immediately produces unmistakable visual feedback on the LCD keycap.
QByteArray renderMiraboxKeyJpeg(const astro::devices::mirabox_m18::MiraboxKeyFace& face,
                                bool active = false,
                                int size = astro::devices::mirabox_m18::kKeyImageSize);

} // namespace astro::ui
