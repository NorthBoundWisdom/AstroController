#include "MockDeviceManager.h"

#include "AstroController/ConsoleCapture/MIDIFramer.h"

#include <mutex>
#include <utility>

namespace astro::ui
{

struct MockDeviceManager::Session
{
    QString name;
    QString error;
    bool powered = false;
    std::unique_ptr<midi::IVirtualMIDIDevice> port;
    capture::MIDIFramer framer;
    std::mutex mutex;
    bool closing = false;
    bool overflow = false;
    QByteArray pending;

    void close()
    {
        {
            std::lock_guard lock(mutex);
            closing = true;
        }
        if (port)
        {
            port->close();
            port.reset();
        }
    }
};

MockDeviceManager::MockDeviceManager(const QVariantList& devices, Factory factory, Feedback feedback)
    : factory_(factory ? std::move(factory) : midi::createVirtualMIDIDevice)
    , feedback_(std::move(feedback))
{
    for (const auto& device : devices)
    {
        const auto row = device.toMap();
        const QString id = row.value(QStringLiteral("id")).toString();
        auto session = std::make_shared<Session>();
        if (id != QStringLiteral("mirabox-m18"))
        {
            session->name = QStringLiteral("Astro ") + row.value(QStringLiteral("name")).toString().remove(QLatin1Char('|'));
        }
        sessions_.emplace(id, std::move(session));
    }
}

MockDeviceManager::~MockDeviceManager()
{
    for (auto& [id, session] : sessions_)
    {
        session->close();
    }
}

bool MockDeviceManager::powered(const QString& id) const
{
    const auto it = sessions_.find(id);
    return it != sessions_.end() && it->second->powered;
}

QVariantMap MockDeviceManager::states() const
{
    QVariantMap result;
    for (const auto& [id, session] : sessions_)
    {
        result.insert(id, QVariantMap{
            {QStringLiteral("powered"), session->powered},
            {QStringLiteral("online"), session->powered && session->error.isEmpty()},
            {QStringLiteral("error"), session->error},
            {QStringLiteral("portName"), session->name}
        });
    }
    return result;
}

bool MockDeviceManager::setPower(const QString& id, bool enabled)
{
    auto it = sessions_.find(id);
    if (it == sessions_.end() || (it->second->powered == enabled && it->second->error.isEmpty()))
    {
        return false;
    }
    auto next = std::make_shared<Session>();
    next->name = it->second->name;
    next->powered = enabled;
    it->second->close();
    it->second = next;
    if (!enabled || next->name.isEmpty())
    {
        return true;
    }

    next->port = factory_();
    // close() takes the same lock before teardown. A callback already copied by a native
    // backend can never post to a destroyed QObject, nor target a later power cycle.
    auto receive = [this, id, weak = std::weak_ptr(next)](const QByteArray& data) {
        auto session = weak.lock();
        if (!session || data.isEmpty())
        {
            return;
        }
        std::lock_guard lock(session->mutex);
        if (session->closing || session->overflow)
        {
            return;
        }
        if (session->pending.isEmpty())
        {
            QMetaObject::invokeMethod(this, [this, id, weak]() {
                if (auto current = weak.lock())
                {
                    drain(id, current);
                }
            }, Qt::QueuedConnection);
        }
        if (data.size() > 65536 - session->pending.size())
        {
            session->overflow = true;
            return;
        }
        session->pending.append(data);
    };
    if (!next->port || !next->port->open(id, next->name, receive, &next->error))
    {
        next->close();
        if (next->error.isEmpty())
        {
            next->error = QStringLiteral("虚拟 MIDI 端口不可用");
        }
    }
    return true;
}

void MockDeviceManager::drain(const QString& id, const std::shared_ptr<Session>& session)
{
    QByteArray bytes;
    bool overflow;
    {
        std::lock_guard lock(session->mutex);
        bytes.swap(session->pending);
        overflow = std::exchange(session->overflow, false);
    }
    const int discarded = session->framer.discardedByteCount();
    for (const auto& message : session->framer.feed(bytes))
    {
        if (session->closing)
        {
            return;
        }
        feedback_(id, message);
    }
    if (!session->closing && (overflow || session->framer.discardedByteCount() != discarded))
    {
        feedback_(id, {});
    }
    if (overflow)
    {
        session->framer.reset();
    }
}

bool MockDeviceManager::send(const QString& id, const QByteArray& bytes)
{
    auto& session = sessions_.at(id);
    if (!session->port || bytes.isEmpty())
    {
        return false;
    }
    if (!session->port->send(bytes, &session->error))
    {
        session->close();
        if (session->error.isEmpty())
        {
            session->error = QStringLiteral("虚拟 MIDI 发送失败");
        }
        return false;
    }
    return true;
}

} // namespace astro::ui
