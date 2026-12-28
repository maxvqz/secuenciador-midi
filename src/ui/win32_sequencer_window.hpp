#pragma once

#include "app/standalone_player.hpp"

#include <windows.h>

#include <cstdint>
#include <functional>

namespace secuenciador {

struct Win32WindowCallbacks {
    std::function<bool(std::uint8_t)> noteOn;
    std::function<bool(std::uint8_t)> noteOff;
    std::function<bool(ScaleMode)> setScale;
    std::function<bool(std::uint32_t)> setBpm;
    std::function<bool()> regenerateSequences;
    std::function<bool()> undo;
    std::function<bool(std::uint8_t, std::uint8_t, std::uint8_t, std::uint8_t, std::uint8_t,
                       bool, bool, bool)> editNote;
    std::function<SequencerSnapshot()> snapshot;
    std::function<bool()> audioFinished;
    std::function<bool()> audioSucceeded;
    std::function<void()> requestStop;
};

int runWin32SequencerWindow(HINSTANCE instance, const Win32WindowCallbacks& callbacks);

} // namespace secuenciador
