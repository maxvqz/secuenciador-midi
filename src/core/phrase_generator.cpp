#include "phrase_generator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace secuenciador {

namespace {

constexpr int kTicksPerCycle = 64;
constexpr std::array<int, 7> kMajorIntervals = {0, 2, 4, 5, 7, 9, 11};
constexpr std::array<int, 7> kNaturalMinorIntervals = {0, 2, 3, 5, 7, 8, 10};
constexpr std::array<int, 5> kDegreeSteps = {-2, -1, 0, 1, 2};
constexpr std::array<double, 5> kBaseStepWeights = {1.0, 4.0, 3.0, 4.0, 1.0};

int positiveModulo(int value, int divisor) {
    const int remainder = value % divisor;
    return remainder < 0 ? remainder + divisor : remainder;
}

} // namespace

PhraseGenerator::PhraseGenerator(std::uint32_t seed) : random_(seed) {}

void PhraseGenerator::start(std::uint8_t tonic, ScaleMode scaleMode) {
    tonic_ = tonic;
    scaleMode_ = scaleMode;
    generateFirstPhrase();
}

void PhraseGenerator::setScaleMode(ScaleMode scaleMode) {
    scaleMode_ = scaleMode;
    for (auto& note : phrase_) {
        if (!editedPitch_[note.id]) {
            note.pitch = static_cast<std::uint8_t>(pitchForDegree(note.scaleDegree));
        }
    }
}

void PhraseGenerator::deriveFromBase(const std::vector<ScheduledNote>& basePhrase,
                                     std::uint8_t tonic, ScaleMode scaleMode,
                                     std::uint8_t anchorPitch) {
    tonic_ = tonic;
    scaleMode_ = scaleMode;
    phrase_.clear();
    if (basePhrase.empty()) {
        return;
    }
    editedPitch_.fill(false);
    editedPosition_.fill(false);
    editedDuration_.fill(false);

    std::vector<int> anchorDegrees;
    int nearestDistance = 128;
    for (int degree = -14; degree <= 14; ++degree) {
        const int distance = std::abs(pitchForDegree(degree) - static_cast<int>(anchorPitch));
        if (distance < nearestDistance) {
            nearestDistance = distance;
            anchorDegrees.clear();
        }
        if (distance == nearestDistance) {
            anchorDegrees.push_back(degree);
        }
    }

    std::vector<double> weights;
    weights.reserve(anchorDegrees.size());
    for (const int degree : anchorDegrees) {
        const int distance = std::abs(pitchForDegree(degree) - static_cast<int>(anchorPitch));
        weights.push_back(distance == 0 ? 1.0 : 1.0 / distance);
    }
    std::discrete_distribution<std::size_t> chooseAnchorDegree(weights.begin(), weights.end());
    int currentDegree = anchorDegrees[chooseAnchorDegree(random_)];
    const int minimumDegree = currentDegree - 7;
    const int maximumDegree = currentDegree + 14;

    phrase_.reserve(basePhrase.size());
    for (const auto& baseNote : basePhrase) {
        if (!phrase_.empty()) {
            auto stepWeights = kBaseStepWeights;
            const bool strongBeat = baseNote.startTick % 4 == 0;
            for (std::size_t index = 0; index < kDegreeSteps.size(); ++index) {
                const int candidateDegree = currentDegree + kDegreeSteps[index];
                if (strongBeat && isStableDegree(candidateDegree)) {
                    stepWeights[index] *= 2.5;
                }
            }
            std::discrete_distribution<std::size_t> chooseStep(stepWeights.begin(),
                                                                stepWeights.end());
            currentDegree = std::clamp(currentDegree + kDegreeSteps[chooseStep(random_)],
                                       minimumDegree, maximumDegree);
        }

        auto derivedNote = baseNote;
        derivedNote.scaleDegree = currentDegree;
        derivedNote.pitch = static_cast<std::uint8_t>(pitchForDegree(currentDegree));
        phrase_.push_back(derivedNote);
    }
}

void PhraseGenerator::generateNextCycle() {
    mutatePhrase();
}

bool PhraseGenerator::editNote(std::uint8_t noteId, std::uint8_t startTick,
                               std::uint8_t pitch, std::uint8_t durationTicks,
                               bool editPitch, bool editPosition, bool editDuration) {
    if (noteId >= editedPitch_.size() || startTick >= kTicksPerCycle || pitch > 127 ||
        durationTicks == 0) {
        return false;
    }

    const auto note = std::find_if(phrase_.begin(), phrase_.end(),
                                   [noteId](const ScheduledNote& candidate) {
                                       return candidate.id == noteId;
                                   });
    if (note == phrase_.end()) {
        return false;
    }

    const bool positionChanged = startTick != note->startTick;
    if (positionChanged &&
        std::any_of(phrase_.begin(), phrase_.end(), [noteId, startTick](const auto& candidate) {
            return candidate.id != noteId && candidate.startTick == startTick;
        })) {
        return false;
    }

    int nextTick = kTicksPerCycle;
    for (const auto& candidate : phrase_) {
        if (candidate.id == noteId) {
            continue;
        }
        if (positionChanged && candidate.startTick < startTick &&
            static_cast<int>(candidate.startTick) + candidate.durationTicks > startTick) {
            return false;
        }
        if (candidate.startTick > startTick) {
            nextTick = std::min(nextTick, static_cast<int>(candidate.startTick));
        }
    }
    const int maximumDuration = std::max(1, nextTick - startTick - 1);
    if (durationTicks > maximumDuration) {
        return false;
    }

    if (editPitch) {
        note->pitch = pitch;
        editedPitch_[noteId] = true;
    }
    if (editPosition && positionChanged) {
        note->startTick = startTick;
        editedPosition_[noteId] = true;
    }
    if (editDuration) {
        note->durationTicks = durationTicks;
        editedDuration_[noteId] = true;
    }

    std::sort(phrase_.begin(), phrase_.end(),
              [](const ScheduledNote& left, const ScheduledNote& right) {
                  return left.startTick < right.startTick;
              });
    updateDurations();
    return true;
}

const std::vector<ScheduledNote> &PhraseGenerator::phrase() const {
    return phrase_;
}

void PhraseGenerator::generateFirstPhrase() {
    phrase_.clear();
    editedPitch_.fill(false);
    editedPosition_.fill(false);
    editedDuration_.fill(false);
    int currentDegree = 0;
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    std::uniform_int_distribution<int> velocityVariation(-6, 6);

    for (int tick = 0; tick < kTicksPerCycle; ++tick) {
        double onsetProbability = 0.0;
        if (tick % 16 == 0) {
            onsetProbability = 1.0;
        } else if (tick % 4 == 0) {
            onsetProbability = 0.68;
        } else if (tick % 4 == 2) {
            onsetProbability = 0.38;
        } else {
            onsetProbability = 0.10;
        }

        if (tick != 0 && chance(random_) >= onsetProbability) {
            continue;
        }

        if (tick != 0) {
            auto weights = kBaseStepWeights;
            const bool strongBeat = tick % 4 == 0;
            for (std::size_t index = 0; index < kDegreeSteps.size(); ++index) {
                const int candidateDegree = currentDegree + kDegreeSteps[index];
                if (strongBeat && isStableDegree(candidateDegree)) {
                    weights[index] *= 2.5;
                }
            }

            std::discrete_distribution<std::size_t> chooseStep(weights.begin(), weights.end());
            currentDegree = std::clamp(currentDegree + kDegreeSteps[chooseStep(random_)], -7, 14);
        }

        const int baseVelocity = tick % 16 == 0 ? 108 : (tick % 4 == 0 ? 96 : 78);
        const int velocity = std::clamp(baseVelocity + velocityVariation(random_), 1, 127);
        phrase_.push_back({static_cast<std::uint8_t>(tick), 1,
                           static_cast<std::uint8_t>(pitchForDegree(currentDegree)),
                           static_cast<std::uint8_t>(velocity), currentDegree,
                           static_cast<std::uint8_t>(phrase_.size())});
    }

    updateDurations();
}

void PhraseGenerator::mutatePhrase() {
    if (phrase_.size() < 2) {
        generateFirstPhrase();
        return;
    }

    std::uniform_int_distribution<int> chooseDirection(0, 1);
    std::vector<std::size_t> pitchCandidates;
    std::vector<std::size_t> rhythmCandidates;
    for (std::size_t index = 1; index < phrase_.size(); ++index) {
        const auto id = phrase_[index].id;
        if (!editedPitch_[id]) {
            pitchCandidates.push_back(index);
        }
        if (!editedPosition_[id]) {
            rhythmCandidates.push_back(index);
        }
    }

    if (!pitchCandidates.empty()) {
        std::uniform_int_distribution<std::size_t> chooseNote(0, pitchCandidates.size() - 1);
        const std::size_t noteIndex = pitchCandidates[chooseNote(random_)];
        const int direction = chooseDirection(random_) == 0 ? -1 : 1;
        int changedDegree = std::clamp(phrase_[noteIndex].scaleDegree + direction, -14, 21);
        if (changedDegree == phrase_[noteIndex].scaleDegree) {
            changedDegree = std::clamp(phrase_[noteIndex].scaleDegree - direction, -14, 21);
        }
        phrase_[noteIndex].scaleDegree = changedDegree;
        phrase_[noteIndex].pitch = static_cast<std::uint8_t>(pitchForDegree(changedDegree));
    }

    if (!rhythmCandidates.empty()) {
        std::uniform_int_distribution<std::size_t> chooseRhythmNote(
            0, rhythmCandidates.size() - 1);
        const std::size_t rhythmIndex = rhythmCandidates[chooseRhythmNote(random_)];
        const int rhythmDirection = chooseDirection(random_) == 0 ? -1 : 1;
        const int shiftedTick = static_cast<int>(phrase_[rhythmIndex].startTick) + rhythmDirection;

        const bool tickAvailable =
            shiftedTick > 0 && shiftedTick < kTicksPerCycle &&
            std::none_of(phrase_.begin(), phrase_.end(),
                         [shiftedTick](const ScheduledNote& note) {
                             return note.startTick == shiftedTick;
                         });
        if (tickAvailable) {
            phrase_[rhythmIndex].startTick = static_cast<std::uint8_t>(shiftedTick);
            std::sort(phrase_.begin(), phrase_.end(),
                      [](const ScheduledNote& left, const ScheduledNote& right) {
                          return left.startTick < right.startTick;
                      });
        }
    }

    updateDurations();
}

void PhraseGenerator::updateDurations() {
    for (std::size_t index = 0; index < phrase_.size(); ++index) {
        const int nextTick =
            index + 1 < phrase_.size() ? phrase_[index + 1].startTick : kTicksPerCycle;
        const int gap = nextTick - phrase_[index].startTick;
        if (!editedDuration_[phrase_[index].id]) {
            phrase_[index].durationTicks =
                static_cast<std::uint8_t>(std::max(1, std::min(4, gap - 1)));
        }
    }
}

int PhraseGenerator::pitchForDegree(int degree) const {
    const int octave = static_cast<int>(std::floor(static_cast<double>(degree) / 7.0));
    const int scaleIndex = positiveModulo(degree, 7);
    const auto &intervals =
        scaleMode_ == ScaleMode::Major ? kMajorIntervals : kNaturalMinorIntervals;
    const int pitch = static_cast<int>(tonic_) + octave * 12 + intervals[scaleIndex];
    return std::clamp(pitch, 0, 127);
}

bool PhraseGenerator::isStableDegree(int degree) const {
    const int scaleIndex = positiveModulo(degree, 7);
    return scaleIndex == 0 || scaleIndex == 2 || scaleIndex == 4;
}

} // namespace secuenciador
