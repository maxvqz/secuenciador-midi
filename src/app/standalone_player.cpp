#include "standalone_player.hpp"

#include <algorithm>
#include <cmath>
#include <mutex>

namespace secuenciador {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kAmplitude = 0.2;
constexpr std::uint64_t kTicksPerCycle = 64;
constexpr std::uint64_t kQuarterNotesPerCycle = 16;

} // namespace

StandalonePlayer::StandalonePlayer(std::uint32_t seed)
    : seed_(seed), baseGenerator_(seed)
{
}

bool StandalonePlayer::noteOn(std::uint8_t pitch)
{
    return enqueue({CommandType::NoteOn, pitch});
}

bool StandalonePlayer::noteOff(std::uint8_t pitch)
{
    return enqueue({CommandType::NoteOff, pitch});
}

bool StandalonePlayer::setScale(ScaleMode scale)
{
    return enqueue({CommandType::SetScale, static_cast<std::uint32_t>(scale)});
}

bool StandalonePlayer::setBpm(std::uint32_t bpm)
{
    if (bpm < 40 || bpm > 240) {
        return false;
    }
    return enqueue({CommandType::SetBpm, bpm});
}

bool StandalonePlayer::regenerateSequences()
{
    return enqueue({CommandType::RegenerateSequences});
}

bool StandalonePlayer::undo()
{
    return enqueue({CommandType::Undo});
}

bool StandalonePlayer::editNote(std::uint8_t anchor, std::uint8_t noteId,
                                std::uint8_t startTick, std::uint8_t pitch,
                                std::uint8_t durationTicks, bool editPitch,
                                bool editPosition, bool editDuration)
{
    if (startTick >= 64 || pitch > 127 || durationTicks == 0) {
        return false;
    }

    Command command{CommandType::EditNote, anchor};
    command.noteId = noteId;
    command.startTick = startTick;
    command.pitch = pitch;
    command.durationTicks = durationTicks;
    command.editPitch = editPitch;
    command.editPosition = editPosition;
    command.editDuration = editDuration;
    return enqueue(command);
}

void StandalonePlayer::requestStop()
{
    stopRequested_.store(true, std::memory_order_relaxed);
}

bool StandalonePlayer::render(float* samples, std::uint32_t frameCount,
                              std::uint32_t sampleRate, std::uint16_t channelCount,
                              std::uint64_t firstFrame)
{
    const auto sampleCount = static_cast<std::size_t>(frameCount) * channelCount;
    std::fill_n(samples, sampleCount, 0.0F);
    if (stopRequested_.load(std::memory_order_relaxed)) {
        return false;
    }

    processCommands(firstFrame, sampleRate);
    for (std::uint32_t frame = 0; frame < frameCount; ++frame) {
        renderFrame(samples, frame, channelCount, sampleRate, firstFrame + frame);
    }
    publishSnapshot(firstFrame + frameCount);
    return !stopRequested_.load(std::memory_order_relaxed);
}

SequencerSnapshot StandalonePlayer::snapshot() const
{
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    return snapshot_;
}

bool StandalonePlayer::enqueue(Command command)
{
    std::lock_guard<std::mutex> lock(commandMutex_);
    if (commandCount_ == kCommandCapacity) {
        return false;
    }
    const std::size_t tail = (commandHead_ + commandCount_) % kCommandCapacity;
    commands_[tail] = command;
    ++commandCount_;
    return true;
}

PhraseGenerator& StandalonePlayer::activeSequence()
{
    return *keySequences_[activeAnchor_];
}

void StandalonePlayer::processCommands(std::uint64_t frame, std::uint32_t sampleRate)
{
    std::array<Command, kCommandCapacity> pending{};
    std::size_t pendingCount = 0;
    {
        std::lock_guard<std::mutex> lock(commandMutex_);
        pendingCount = commandCount_;
        for (std::size_t index = 0; index < pendingCount; ++index) {
            pending[index] = commands_[commandHead_];
            commandHead_ = (commandHead_ + 1) % kCommandCapacity;
        }
        commandCount_ = 0;
    }

    for (std::size_t index = 0; index < pendingCount; ++index) {
        const auto& command = pending[index];
        switch (command.type) {
        case CommandType::NoteOn:
            startPhrase(static_cast<std::uint8_t>(command.value), frame, sampleRate);
            break;
        case CommandType::NoteOff:
            if (phraseActive_ && activeAnchor_ == command.value) {
                stopAfterCycle_ = true;
            }
            break;
        case CommandType::SetScale: {
            const auto newScale = static_cast<ScaleMode>(command.value);
            if (newScale != scale_) {
                scale_ = newScale;
                if (basePhraseReady_) {
                    baseGenerator_.setScaleMode(scale_);
                    basePhrase_ = baseGenerator_.phrase();
                    for (auto& sequence : keySequences_) {
                        if (sequence) {
                            sequence->setScaleMode(scale_);
                        }
                    }
                }
                if (phraseActive_) {
                    restartPhrase(frame, sampleRate, stopAfterCycle_);
                }
            }
            break;
        }
        case CommandType::SetBpm:
            pendingBpm_ = command.value;
            if (phraseActive_) {
                bpmPending_ = true;
            } else {
                applyPendingBpm();
            }
            break;
        case CommandType::EditNote:
            if (command.value < keySequences_.size() && keySequences_[command.value]) {
                auto& sequence = *keySequences_[command.value];
                PhraseGenerator previous = sequence;
                if (sequence.editNote(command.noteId, command.startTick, command.pitch,
                                      command.durationTicks, command.editPitch,
                                      command.editPosition, command.editDuration)) {
                    recordUndo(EditUndo{static_cast<std::uint8_t>(command.value),
                                        std::move(previous)});
                }
            }
            break;
        case CommandType::RegenerateSequences:
            regenerateAllSequences(frame, sampleRate);
            break;
        case CommandType::Undo:
            undoLastAction(frame, sampleRate);
            break;
        }
    }
}

void StandalonePlayer::startPhrase(std::uint8_t anchor, std::uint64_t frame,
                                   std::uint32_t sampleRate)
{
    applyPendingBpm();
    if (!basePhraseReady_) {
        baseTonic_ = anchor;
        baseGenerator_.start(baseTonic_, scale_);
        basePhrase_ = baseGenerator_.phrase();
        basePhraseReady_ = true;
    }
    activeAnchor_ = anchor;
    ensureSequence(activeAnchor_);
    phraseActive_ = true;
    stopAfterCycle_ = false;
    cycleStartFrame_ = frame;
    cycleFrameCount_ = framesPerCycle(sampleRate);
    nextNoteIndex_ = 0;
    sounding_ = false;
    phase_ = 0.0;
}

std::uint32_t StandalonePlayer::generationSeed() const
{
    return seed_ + (0x9e3779b9U * generation_);
}

void StandalonePlayer::ensureSequence(std::uint8_t anchor)
{
    auto& sequence = keySequences_[anchor];
    if (!sequence) {
        const auto keySeed =
            generationSeed() ^ (0x9e3779b9U * (static_cast<std::uint32_t>(anchor) + 1));
        sequence = std::make_unique<PhraseGenerator>(keySeed);
        sequence->deriveFromBase(basePhrase_, baseTonic_, scale_, anchor);
    }
}

void StandalonePlayer::recordUndo(UndoAction action)
{
    if (undoHistory_.size() == kUndoHistoryCapacity) {
        undoHistory_.pop_front();
    }
    undoHistory_.push_back(std::move(action));
}

StandalonePlayer::GenerationState StandalonePlayer::saveGenerationState() const
{
    GenerationState state(baseGenerator_);
    state.basePhrase = basePhrase_;
    state.baseTonic = baseTonic_;
    state.basePhraseReady = basePhraseReady_;
    state.generation = generation_;
    for (std::size_t index = 0; index < keySequences_.size(); ++index) {
        if (keySequences_[index]) {
            state.keySequences.emplace_back(static_cast<std::uint8_t>(index),
                                             *keySequences_[index]);
        }
    }
    return state;
}

void StandalonePlayer::regenerateAllSequences(std::uint64_t frame,
                                              std::uint32_t sampleRate)
{
    recordUndo(RegenerationUndo{saveGenerationState()});
    ++generation_;
    const std::uint32_t newSeed = generationSeed();

    PhraseGenerator newBase(newSeed);
    if (basePhraseReady_) {
        newBase.start(baseTonic_, scale_);
        basePhrase_ = newBase.phrase();
    } else {
        basePhrase_.clear();
    }
    baseGenerator_ = std::move(newBase);

    for (std::size_t index = 0; index < keySequences_.size(); ++index) {
        if (keySequences_[index]) {
            keySequences_[index].reset();
            ensureSequence(static_cast<std::uint8_t>(index));
        }
    }
    if (phraseActive_) {
        restartPhrase(frame, sampleRate, stopAfterCycle_);
    }
}

void StandalonePlayer::undoLastAction(std::uint64_t frame, std::uint32_t sampleRate)
{
    if (undoHistory_.empty()) {
        return;
    }

    UndoAction action = std::move(undoHistory_.back());
    undoHistory_.pop_back();
    if (auto* edit = std::get_if<EditUndo>(&action)) {
        keySequences_[edit->anchor] =
            std::make_unique<PhraseGenerator>(std::move(edit->sequence));
        keySequences_[edit->anchor]->setScaleMode(scale_);
        if (phraseActive_ && activeAnchor_ == edit->anchor) {
            restartPhrase(frame, sampleRate, stopAfterCycle_);
        }
        return;
    }

    auto& regeneration = std::get<RegenerationUndo>(action);
    restoreGenerationState(std::move(regeneration.state), frame, sampleRate);
}

void StandalonePlayer::restoreGenerationState(GenerationState state,
                                              std::uint64_t frame,
                                              std::uint32_t sampleRate)
{
    baseGenerator_ = std::move(state.baseGenerator);
    basePhrase_ = std::move(state.basePhrase);
    baseTonic_ = state.baseTonic;
    basePhraseReady_ = state.basePhraseReady;
    generation_ = state.generation;
    for (auto& sequence : keySequences_) {
        sequence.reset();
    }
    for (auto& entry : state.keySequences) {
        keySequences_[entry.first] =
            std::make_unique<PhraseGenerator>(std::move(entry.second));
    }

    baseGenerator_.setScaleMode(scale_);
    basePhrase_ = baseGenerator_.phrase();
    for (auto& sequence : keySequences_) {
        if (sequence) {
            sequence->setScaleMode(scale_);
        }
    }
    if (phraseActive_) {
        ensureSequence(activeAnchor_);
        restartPhrase(frame, sampleRate, stopAfterCycle_);
    }
}

void StandalonePlayer::restartPhrase(std::uint64_t frame, std::uint32_t sampleRate,
                                     bool stopAtCycleEnd)
{
    applyPendingBpm();
    phraseActive_ = true;
    stopAfterCycle_ = stopAtCycleEnd;
    cycleStartFrame_ = frame;
    cycleFrameCount_ = framesPerCycle(sampleRate);
    nextNoteIndex_ = 0;
    sounding_ = false;
    phase_ = 0.0;
}

void StandalonePlayer::renderFrame(float* samples, std::uint32_t frameIndex,
                                   std::uint16_t channelCount, std::uint32_t sampleRate,
                                   std::uint64_t absoluteFrame)
{
    if (!phraseActive_) {
        return;
    }

    while (absoluteFrame >= cycleStartFrame_ + cycleFrameCount_) {
        if (stopAfterCycle_) {
            phraseActive_ = false;
            sounding_ = false;
            return;
        }
        activeSequence().generateNextCycle();
        cycleStartFrame_ += cycleFrameCount_;
        applyPendingBpm();
        cycleFrameCount_ = framesPerCycle(sampleRate);
        nextNoteIndex_ = 0;
        sounding_ = false;
    }

    const auto& phrase = activeSequence().phrase();
    if (sounding_ && absoluteFrame >= noteEndFrame_) {
        sounding_ = false;
    }

    while (nextNoteIndex_ < phrase.size()) {
        const auto& note = phrase[nextNoteIndex_];
        const std::uint64_t noteStartFrame =
            cycleStartFrame_ + static_cast<std::uint64_t>(note.startTick) * cycleFrameCount_ /
                                   kTicksPerCycle;
        if (noteStartFrame > absoluteFrame) {
            break;
        }

        currentVelocity_ = note.velocity;
        noteStartFrame_ = noteStartFrame;
        noteEndFrame_ =
            cycleStartFrame_ +
            static_cast<std::uint64_t>(note.startTick + note.durationTicks) * cycleFrameCount_ /
                kTicksPerCycle;
        currentPitch_ = note.pitch;
        const double frequency = 440.0 * std::pow(2.0, (currentPitch_ - 69) / 12.0);
        phaseStep_ = 2.0 * kPi * frequency / sampleRate;
        phase_ = 0.0;
        sounding_ = true;
        ++nextNoteIndex_;
    }

    if (!sounding_) {
        return;
    }

    const std::uint64_t elapsedFrames = absoluteFrame - noteStartFrame_;
    const std::uint64_t remainingFrames = noteEndFrame_ - absoluteFrame;
    const std::uint64_t attackFrames = std::max<std::uint64_t>(1, sampleRate / 200);
    const std::uint64_t releaseFrames = std::max<std::uint64_t>(1, sampleRate / 100);
    double envelope = 1.0;
    if (elapsedFrames < attackFrames) {
        envelope = static_cast<double>(elapsedFrames) / attackFrames;
    }
    if (remainingFrames < releaseFrames) {
        envelope = std::min(envelope, static_cast<double>(remainingFrames) / releaseFrames);
    }

    const float amplitude = static_cast<float>(
        std::sin(phase_) * kAmplitude * (currentVelocity_ / 127.0) * envelope);
    for (std::uint16_t channel = 0; channel < channelCount; ++channel) {
        samples[static_cast<std::size_t>(frameIndex) * channelCount + channel] = amplitude;
    }

    phase_ += phaseStep_;
    if (phase_ >= 2.0 * kPi) {
        phase_ -= 2.0 * kPi;
    }
}

void StandalonePlayer::publishSnapshot(std::uint64_t frame)
{
    SequencerSnapshot current;
    current.phraseActive = phraseActive_;
    current.anchor = activeAnchor_;
    current.baseTonic = baseTonic_;
    current.bpm = bpm_;
    current.pendingBpm = pendingBpm_;
    current.bpmPending = bpmPending_;
    current.scale = scale_;
    current.canUndo = !undoHistory_.empty();
    if (phraseActive_) {
        const auto& phrase = activeSequence().phrase();
        current.noteCount = std::min(phrase.size(), current.notes.size());
        std::copy_n(phrase.begin(), current.noteCount, current.notes.begin());
        if (cycleFrameCount_ > 0 && frame > cycleStartFrame_) {
            const auto offset = std::min(frame - cycleStartFrame_, cycleFrameCount_ - 1);
            current.playheadTick = static_cast<std::uint8_t>(
                std::min<std::uint64_t>(63, offset * kTicksPerCycle / cycleFrameCount_));
        }
    }

    std::lock_guard<std::mutex> lock(snapshotMutex_);
    snapshot_ = current;
}

std::uint64_t StandalonePlayer::framesPerCycle(std::uint32_t sampleRate) const
{
    return static_cast<std::uint64_t>(sampleRate) * 60 * kQuarterNotesPerCycle / bpm_;
}

void StandalonePlayer::applyPendingBpm()
{
    if (bpmPending_) {
        bpm_ = pendingBpm_;
        bpmPending_ = false;
    }
}

} // namespace secuenciador
