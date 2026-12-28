#pragma once

#include <cstdint>
#include <functional>

namespace secuenciador {

using AudioRenderCallback =
    std::function<bool(float *samples, std::uint32_t frameCount, std::uint32_t sampleRate,
                       std::uint16_t channelCount, std::uint64_t firstFrame)>;

bool runWasapiAudioOutput(const AudioRenderCallback &render);

} // namespace secuenciador
