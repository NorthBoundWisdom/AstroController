#pragma once

#include <CoreMIDI/CoreMIDI.h>
#include <atomic>
#include <future>
#include <thread>

namespace astro::midi::detail
{

// The client creation thread must service Core Foundation notifications for
// cross-process discovery. CLI and offscreen Qt loops do not run CFRunLoop.
// Keep one process client as recommended by MIDIClientDispose. Ports and
// virtual endpoints are still explicitly disposed by their individual owners.
class CoreClient
{
public:
    CoreClient()
    {
        std::promise<OSStatus> ready;
        auto started = ready.get_future();
        worker_ = std::thread([this, result = std::move(ready)]() mutable {
            const auto status = MIDIClientCreateWithBlock(
                CFSTR("AstroControllerCoreMIDI"), &client_, ^(const MIDINotification*) {});
            result.set_value(status);
            if (status == noErr)
            {
                while (!stopping_)
                {
                    if (CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, false) == kCFRunLoopRunFinished)
                        break;
                }
            }
        });
        status_ = started.get();
    }
    ~CoreClient()
    {
        stopping_ = true;
        worker_.join();
    }

    OSStatus get(MIDIClientRef& result) const
    {
        if (status_ == noErr)
            result = client_;
        return status_;
    }

private:
    std::atomic<bool> stopping_{false};
    std::thread worker_;
    MIDIClientRef client_ = 0;
    OSStatus status_ = noErr;
};

inline OSStatus coreClient(MIDIClientRef& result)
{
    static CoreClient process;
    return process.get(result);
}

} // namespace astro::midi::detail
