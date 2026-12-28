#pragma once

#include "core/phrase_generator.hpp"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <utility>
#include <variant>
#include <vector>

namespace secuenciador {

struct SequencerSnapshot {
    std::array<ScheduledNote, 64> notes{};
    std::size_t noteCount = 0;
    std::uint8_t playheadTick = 0;
    std::uint8_t anchor = 60;
    std::uint8_t baseTonic = 60;
    std::uint32_t bpm = 120;
    std::uint32_t pendingBpm = 120;
    ScaleMode scale = ScaleMode::Major;
    bool phraseActive = false;
    bool bpmPending = false;
    bool canUndo = false;
};

class StandalonePlayer {
  public:
    explicit StandalonePlayer(std::uint32_t seed);

    bool noteOn(std::uint8_t pitch);
    bool noteOff(std::uint8_t pitch);
    bool setScale(ScaleMode scale);
    bool setBpm(std::uint32_t bpm);
    bool regenerateSequences();
    bool undo();
    bool editNote(std::uint8_t anchor, std::uint8_t noteId, std::uint8_t startTick,
                  std::uint8_t pitch, std::uint8_t durationTicks, bool editPitch,
                  bool editPosition, bool editDuration);
    void requestStop();

    bool render(float* samples, std::uint32_t frameCount, std::uint32_t sampleRate,
                std::uint16_t channelCount, std::uint64_t firstFrame);
    SequencerSnapshot snapshot() const;

  private:
    enum class CommandType {
        NoteOn,
        NoteOff,
        SetScale,
        SetBpm,
        EditNote,
        RegenerateSequences,
        Undo
    };

    struct Command {
        CommandType type = CommandType::NoteOn;
        std::uint32_t value = 0;
        std::uint8_t noteId = 0;
        std::uint8_t startTick = 0;
        std::uint8_t pitch = 0;
        std::uint8_t durationTicks = 0;
        bool editPitch = false;
        bool editPosition = false;
        bool editDuration = false;
    };

    struct EditUndo {
        EditUndo(std::uint8_t anchorValue, PhraseGenerator previous)
            : anchor(anchorValue), sequence(std::move(previous))
        {
        }

        std::uint8_t anchor;
        PhraseGenerator sequence;
    };

    struct GenerationState {
        explicit GenerationState(const PhraseGenerator& base) : baseGenerator(base) {}

        PhraseGenerator baseGenerator;
        std::vector<std::pair<std::uint8_t, PhraseGenerator>> keySequences;
        std::vector<ScheduledNote> basePhrase;
        std::uint8_t baseTonic = 60;
        std::uint32_t generation = 0;
        bool basePhraseReady = false;
    };

    struct RegenerationUndo {
        explicit RegenerationUndo(GenerationState previous)
            : state(std::move(previous))
        {
        }

        GenerationState state;
    };

    using UndoAction = std::variant<EditUndo, RegenerationUndo>;

    bool enqueue(Command command);
    PhraseGenerator& activeSequence();
    void processCommands(std::uint64_t frame, std::uint32_t sampleRate);
    void startPhrase(std::uint8_t anchor, std::uint64_t frame, std::uint32_t sampleRate);
    void restartPhrase(std::uint64_t frame, std::uint32_t sampleRate, bool stopAtCycleEnd);
    std::uint32_t generationSeed() const;
    void recordUndo(UndoAction action);
    GenerationState saveGenerationState() const;
    void regenerateAllSequences(std::uint64_t frame, std::uint32_t sampleRate);
    void undoLastAction(std::uint64_t frame, std::uint32_t sampleRate);
    void restoreGenerationState(GenerationState state, std::uint64_t frame,
                               std::uint32_t sampleRate);
    void ensureSequence(std::uint8_t anchor);
    void renderFrame(float* samples, std::uint32_t frameIndex, std::uint16_t channelCount,
                     std::uint32_t sampleRate, std::uint64_t absoluteFrame);
    void publishSnapshot(std::uint64_t frame);
    std::uint64_t framesPerCycle(std::uint32_t sampleRate) const;
    void applyPendingBpm();

    static constexpr std::size_t kCommandCapacity = 64;
    static constexpr std::size_t kUndoHistoryCapacity = 32;

    std::uint32_t seed_;
    PhraseGenerator baseGenerator_;
    ScaleMode scale_ = ScaleMode::Major;
    std::array<std::unique_ptr<PhraseGenerator>, 128> keySequences_{};
    std::deque<UndoAction> undoHistory_;
    std::array<Command, kCommandCapacity> commands_{};
    std::size_t commandHead_ = 0;
    std::size_t commandCount_ = 0;
    mutable std::mutex commandMutex_;
    mutable std::mutex snapshotMutex_;
    SequencerSnapshot snapshot_{};
    std::vector<ScheduledNote> basePhrase_;
    std::uint8_t baseTonic_ = 60;
    std::uint8_t activeAnchor_ = 60;
    std::uint8_t currentPitch_ = 60;
    std::uint8_t currentVelocity_ = 0;
    std::size_t nextNoteIndex_ = 0;
    std::uint64_t cycleStartFrame_ = 0;
    std::uint64_t cycleFrameCount_ = 0;
    std::uint64_t noteStartFrame_ = 0;
    std::uint64_t noteEndFrame_ = 0;
    std::uint32_t bpm_ = 120;
    std::uint32_t pendingBpm_ = 120;
    std::uint32_t generation_ = 0;
    double phase_ = 0.0;
    double phaseStep_ = 0.0;
    bool phraseActive_ = false;
    bool basePhraseReady_ = false;
    bool sounding_ = false;
    bool stopAfterCycle_ = false;
    bool bpmPending_ = false;
    std::atomic<bool> stopRequested_{false};
};

} // namespace secuenciador
