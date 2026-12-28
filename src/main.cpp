#include "app/standalone_player.hpp"
#include "audio/wasapi_output.hpp"
#include "ui/win32_sequencer_window.hpp"

#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>

int main()
{
    const auto seed = static_cast<std::uint32_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    secuenciador::StandalonePlayer player(seed);
    std::atomic<bool> audioFinished{false};
    std::atomic<bool> audioSucceeded{false};

    std::thread audioThread([&player, &audioFinished, &audioSucceeded] {
        const bool succeeded = secuenciador::runWasapiAudioOutput(
            [&player](float* samples, std::uint32_t frames, std::uint32_t sampleRate,
                      std::uint16_t channels, std::uint64_t firstFrame) {
                return player.render(samples, frames, sampleRate, channels, firstFrame);
            });
        audioSucceeded.store(succeeded, std::memory_order_relaxed);
        audioFinished.store(true, std::memory_order_release);
    });

    secuenciador::Win32WindowCallbacks callbacks;
    callbacks.noteOn = [&player](std::uint8_t pitch) { return player.noteOn(pitch); };
    callbacks.noteOff = [&player](std::uint8_t pitch) { return player.noteOff(pitch); };
    callbacks.setScale = [&player](secuenciador::ScaleMode scale) {
        return player.setScale(scale);
    };
    callbacks.setBpm = [&player](std::uint32_t bpm) { return player.setBpm(bpm); };
    callbacks.regenerateSequences = [&player] { return player.regenerateSequences(); };
    callbacks.undo = [&player] { return player.undo(); };
    callbacks.editNote = [&player](std::uint8_t anchor, std::uint8_t noteId,
                                   std::uint8_t startTick, std::uint8_t pitch,
                                   std::uint8_t durationTicks, bool editPitch,
                                   bool editPosition, bool editDuration) {
        return player.editNote(anchor, noteId, startTick, pitch, durationTicks, editPitch,
                              editPosition, editDuration);
    };
    callbacks.snapshot = [&player] { return player.snapshot(); };
    callbacks.audioFinished = [&audioFinished] {
        return audioFinished.load(std::memory_order_acquire);
    };
    callbacks.audioSucceeded = [&audioSucceeded] {
        return audioSucceeded.load(std::memory_order_relaxed);
    };
    callbacks.requestStop = [&player] { player.requestStop(); };

    const int windowResult =
        secuenciador::runWin32SequencerWindow(GetModuleHandleW(nullptr), callbacks);
    player.requestStop();
    audioThread.join();

    if (windowResult != 0 || !audioSucceeded.load(std::memory_order_relaxed)) {
        return 1;
    }
    return 0;
}
