#include "AstroController/ConsoleUI/ConsoleAppController.h"

namespace astro::ui
{

// The publisher delivers one complete DAW -> simulated surface message. Never
// dispatch these bytes as operator input, hardware observations or outgoing MIDI.
bool ConsoleAppController::applyMockFeedback(const QString& id, const QByteArray& bytes)
{
    if (mode_ != QStringLiteral("mock"))
    {
        return false;
    }
    if (id == QStringLiteral("faderport"))
    {
        return faderPort_.applyMockFeedback(bytes);
    }
    if (id == QStringLiteral("xtouch-one"))
    {
        return xTouchOne_.applyMockFeedback(bytes);
    }
    if (id == QStringLiteral("xtouch-compact"))
    {
        return xTouchCompact_.applyRxMIDI(bytes);
    }
    if (id == QStringLiteral("bcr2000"))
    {
        return bcr2000_.applyRxMIDI(bytes);
    }
    if (id == QStringLiteral("command8"))
    {
        return command8_.applyMockFeedback(bytes, nowMs());
    }
    return false;
}

} // namespace astro::ui
