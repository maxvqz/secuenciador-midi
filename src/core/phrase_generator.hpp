#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <vector>

namespace secuenciador {

enum class ScaleMode { Major, NaturalMinor };

struct ScheduledNote {
    std::uint8_t startTick;
    std::uint8_t durationTicks;
    std::uint8_t pitch;
    std::uint8_t velocity;
    int scaleDegree;
    std::uint8_t id = 0;
};

class PhraseGenerator {
  public:
    explicit PhraseGenerator(std::uint32_t seed);

    void start(std::uint8_t tonic, ScaleMode scaleMode);
    void setScaleMode(ScaleMode scaleMode);
    void deriveFromBase(const std::vector<ScheduledNote>& basePhrase, std::uint8_t tonic,
                        ScaleMode scaleMode, std::uint8_t anchorPitch);
    void generateNextCycle();
    bool editNote(std::uint8_t noteId, std::uint8_t startTick, std::uint8_t pitch,
                  std::uint8_t durationTicks, bool editPitch, bool editPosition,
                  bool editDuration);

    const std::vector<ScheduledNote> &phrase() const;

  private:
    void generateFirstPhrase();
    void mutatePhrase();
    void updateDurations();
    int pitchForDegree(int degree) const;
    bool isStableDegree(int degree) const;

    std::uint8_t tonic_ = 60;
    ScaleMode scaleMode_ = ScaleMode::Major;
    std::mt19937 random_;
    std::vector<ScheduledNote> phrase_;
    std::array<bool, 64> editedPitch_{};
    std::array<bool, 64> editedPosition_{};
    std::array<bool, 64> editedDuration_{};
};

} // namespace secuenciador
