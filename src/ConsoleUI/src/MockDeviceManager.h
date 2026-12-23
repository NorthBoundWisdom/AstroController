#pragma once

#include "AstroController/ConsoleMIDI/VirtualMIDI.h"

#include <QObject>
#include <QVariantMap>

#include <functional>
#include <map>
#include <memory>

namespace astro::ui
{

/// Each power cycle has its own receive queue and MIDI parser, independent of panel selection.
class MockDeviceManager : public QObject
{
public:
    using Factory = std::function<std::unique_ptr<midi::IVirtualMIDIDevice>()>;
    using Feedback = std::function<void(const QString&, const QByteArray&)>;

    MockDeviceManager(const QVariantList& devices, Factory factory, Feedback feedback);
    ~MockDeviceManager() override;

    bool powered(const QString& id) const;
    bool setPower(const QString& id, bool enabled);
    QVariantMap states() const;
    bool send(const QString& id, const QByteArray& bytes);

private:
    struct Session;
    void drain(const QString& id, const std::shared_ptr<Session>& session);

    Factory factory_;
    Feedback feedback_;
    std::map<QString, std::shared_ptr<Session>> sessions_;
};

} // namespace astro::ui
