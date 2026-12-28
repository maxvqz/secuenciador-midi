#include "win32_sequencer_window.hpp"

#include <algorithm>
#include <array>
#include <cwchar>
#include <iterator>
#include <string>

namespace secuenciador {

namespace {

constexpr wchar_t kWindowClassName[] = L"SecuenciadorMidiWindow";
constexpr int kScaleControlId = 1001;
constexpr int kBpmEditId = 1002;
constexpr int kBpmApplyId = 1003;
constexpr int kStatusControlId = 1004;
constexpr int kRegenerateButtonId = 1005;
constexpr int kUndoButtonId = 1006;
constexpr UINT_PTR kRefreshTimerId = 1;
constexpr ULONGLONG kFeedbackDurationMs = 4000;
constexpr ULONGLONG kConfirmationDurationMs = 2500;
constexpr std::array<WORD, 13> kNoteKeys = {
    'A', 'W', 'S', 'E', 'D', 'F', 'T', 'G', 'Y', 'H', 'U', 'J', 'K'
};
constexpr std::array<const wchar_t*, 12> kPitchNames = {
    L"C", L"C#", L"D", L"D#", L"E", L"F", L"F#", L"G", L"G#", L"A", L"A#", L"B"
};
constexpr COLORREF kBackgroundColor = RGB(25, 28, 34);
constexpr COLORREF kGridColor = RGB(55, 61, 70);
constexpr COLORREF kBarColor = RGB(91, 101, 114);
constexpr COLORREF kNoteColor = RGB(63, 165, 208);
constexpr COLORREF kSelectedNoteColor = RGB(109, 207, 238);
constexpr COLORREF kResizeHandleColor = RGB(28, 78, 97);
constexpr COLORREF kPlayheadColor = RGB(236, 104, 83);
constexpr COLORREF kTextColor = RGB(224, 229, 235);
constexpr int kResizeHandleWidth = 10;

struct PianoRollLayout {
    RECT plot{};
    int lowestPitch = 0;
    int highestPitch = 0;
    int pitchCount = 0;
};

struct WindowState {
    Win32WindowCallbacks callbacks;
    SequencerSnapshot snapshot;
    std::array<bool, 13> noteKeysDown{};
    bool scaleKeysDown[2] = {false, false};
    bool editingNote = false;
    bool resizingNote = false;
    ScheduledNote originalNote{};
    ScheduledNote previewNote{};
    int dragTickOffset = 0;
    int dragPitchOffset = 0;
    int resizeTickOffset = 0;
    HWND scaleCombo = nullptr;
    HWND bpmEdit = nullptr;
    HWND status = nullptr;
    HWND undoButton = nullptr;
    std::wstring statusText;
    ULONGLONG feedbackExpiresAt = 0;
    bool feedbackActive = false;
    bool feedbackSticky = false;
    bool audioErrorShown = false;
};

std::wstring pitchName(std::uint8_t pitch)
{
    const int midiPitch = pitch;
    const int octave = midiPitch / 12 - 1;
    return std::wstring(kPitchNames[static_cast<std::size_t>(midiPitch % 12)]) +
           std::to_wstring(octave);
}

PianoRollLayout pianoRollLayout(const RECT& client, const SequencerSnapshot& snapshot)
{
    PianoRollLayout layout;
    layout.plot = {64, 144, client.right - 20, client.bottom - 34};
    layout.lowestPitch = snapshot.anchor;
    layout.highestPitch = snapshot.anchor;
    for (std::size_t index = 0; index < snapshot.noteCount; ++index) {
        layout.lowestPitch =
            std::min(layout.lowestPitch, static_cast<int>(snapshot.notes[index].pitch));
        layout.highestPitch =
            std::max(layout.highestPitch, static_cast<int>(snapshot.notes[index].pitch));
    }
    layout.lowestPitch = std::max(0, layout.lowestPitch - 6);
    layout.highestPitch = std::min(127, layout.highestPitch + 6);
    if (layout.highestPitch - layout.lowestPitch < 23) {
        const int center = (layout.highestPitch + layout.lowestPitch) / 2;
        layout.lowestPitch = std::max(0, center - 12);
        layout.highestPitch = std::min(127, layout.lowestPitch + 23);
        layout.lowestPitch = std::max(0, layout.highestPitch - 23);
    }
    layout.pitchCount = layout.highestPitch - layout.lowestPitch + 1;
    return layout;
}

int tickAtX(const PianoRollLayout& layout, int x)
{
    const int left = static_cast<int>(layout.plot.left);
    const int width = static_cast<int>(layout.plot.right - layout.plot.left);
    const int offset = std::clamp(x - left, 0, width - 1);
    return std::min(63, offset * 64 / width);
}

int pitchAtY(const PianoRollLayout& layout, int y)
{
    const int top = static_cast<int>(layout.plot.top);
    const int bottom = static_cast<int>(layout.plot.bottom);
    const int height = bottom - top;
    const int offset =
        std::clamp((bottom - 1 - y) * layout.pitchCount / height, 0, layout.pitchCount - 1);
    return layout.lowestPitch + offset;
}

RECT noteRectangle(const PianoRollLayout& layout, const ScheduledNote& note)
{
    const int width = layout.plot.right - layout.plot.left;
    const int height = layout.plot.bottom - layout.plot.top;
    const int x1 = layout.plot.left + width * note.startTick / 64;
    const int x2 =
        layout.plot.left + width * (note.startTick + note.durationTicks) / 64;
    const int y1 = layout.plot.bottom -
        (static_cast<int>(note.pitch) + 1 - layout.lowestPitch) * height /
            layout.pitchCount;
    const int y2 = layout.plot.bottom -
        (static_cast<int>(note.pitch) - layout.lowestPitch) * height /
            layout.pitchCount;
    return {x1 + 1, y1 + 1, std::max(x1 + 4, x2 - 1), std::max(y1 + 3, y2 - 1)};
}

int maximumDuration(const SequencerSnapshot& snapshot, std::uint8_t noteId,
                    std::uint8_t startTick)
{
    int nextTick = 64;
    for (std::size_t index = 0; index < snapshot.noteCount; ++index) {
        const auto& note = snapshot.notes[index];
        if (note.id != noteId && note.startTick > startTick) {
            nextTick = std::min(nextTick, static_cast<int>(note.startTick));
        }
    }
    return std::max(1, nextTick - startTick - 1);
}

bool canMoveNote(const SequencerSnapshot& snapshot, std::uint8_t noteId,
                 std::uint8_t startTick, std::uint8_t durationTicks)
{
    for (std::size_t index = 0; index < snapshot.noteCount; ++index) {
        const auto& note = snapshot.notes[index];
        if (note.id == noteId) {
            continue;
        }
        if (note.startTick == startTick) {
            return false;
        }
        if (note.startTick < startTick &&
            static_cast<int>(note.startTick) + note.durationTicks > startTick) {
            return false;
        }
    }
    return durationTicks <= maximumDuration(snapshot, noteId, startTick);
}

void setLiveStatus(WindowState& state, const std::wstring& text)
{
    if (state.feedbackActive) {
        if (state.feedbackSticky || GetTickCount64() < state.feedbackExpiresAt) {
            return;
        }
        state.feedbackActive = false;
    }

    if (state.statusText != text) {
        state.statusText = text;
        if (state.status != nullptr) {
            SetWindowTextW(state.status, state.statusText.c_str());
        }
    }
}

void showFeedback(WindowState& state, const std::wstring& text,
                  ULONGLONG durationMs = kFeedbackDurationMs)
{
    state.statusText = text;
    state.feedbackActive = true;
    state.feedbackSticky = durationMs == 0;
    state.feedbackExpiresAt = state.feedbackSticky ? 0 : GetTickCount64() + durationMs;
    if (state.status != nullptr) {
        SetWindowTextW(state.status, state.statusText.c_str());
    }
}

void releasePressedKeys(WindowState& state)
{
    for (std::size_t index = 0; index < state.noteKeysDown.size(); ++index) {
        if (state.noteKeysDown[index]) {
            state.noteKeysDown[index] = false;
            if (state.callbacks.noteOff &&
                !state.callbacks.noteOff(static_cast<std::uint8_t>(60 + index))) {
                showFeedback(state, L"No se pudo enviar la liberación de una tecla.");
            }
        }
    }
}

void createControls(HWND window, WindowState& state)
{
    CreateWindowExW(0, L"STATIC", L"Escala", WS_CHILD | WS_VISIBLE,
                    18, 18, 55, 22, window, nullptr, nullptr, nullptr);
    state.scaleCombo = CreateWindowExW(
        0, L"COMBOBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        75, 14, 190, 160, window, reinterpret_cast<HMENU>(kScaleControlId),
        nullptr, nullptr);
    SendMessageW(state.scaleCombo, CB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(L"Mayor / jónico"));
    SendMessageW(state.scaleCombo, CB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(L"Menor natural / eólico"));
    SendMessageW(state.scaleCombo, CB_SETCURSEL,
                 state.snapshot.scale == ScaleMode::Major ? 0 : 1, 0);

    CreateWindowExW(0, L"STATIC", L"BPM", WS_CHILD | WS_VISIBLE,
                    290, 18, 35, 22, window, nullptr, nullptr, nullptr);
    state.bpmEdit = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"120",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_RIGHT,
        330, 14, 70, 25, window, reinterpret_cast<HMENU>(kBpmEditId),
        nullptr, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Aplicar BPM",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    410, 14, 100, 25, window,
                    reinterpret_cast<HMENU>(kBpmApplyId), nullptr, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Nueva semilla",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    525, 14, 120, 25, window,
                    reinterpret_cast<HMENU>(kRegenerateButtonId), nullptr, nullptr);
    state.undoButton = CreateWindowExW(
        0, L"BUTTON", L"Deshacer",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON | WS_DISABLED,
        660, 14, 95, 25, window,
        reinterpret_cast<HMENU>(kUndoButtonId), nullptr, nullptr);

    state.status = CreateWindowExW(
        0, L"STATIC", L"Mantén una tecla para iniciar la secuencia.",
        WS_CHILD | WS_VISIBLE, 18, 52, 740, 22, window,
        reinterpret_cast<HMENU>(kStatusControlId), nullptr, nullptr);

    CreateWindowExW(
        0, L"STATIC",
        L"Teclas: A W S E D F T G Y H U J K (Do4–Do5). Esc cierra. "
        L"El BPM cambia al comenzar el siguiente ciclo.",
        WS_CHILD | WS_VISIBLE, 18, 79, 950, 22, window, nullptr, nullptr, nullptr);
    CreateWindowExW(
        0, L"STATIC",
        L"Piano-roll: arrastra el cuerpo para mover; el asa rayada derecha cambia la duración.",
        WS_CHILD | WS_VISIBLE, 18, 106, 950, 22, window, nullptr, nullptr, nullptr);
}

void drawPianoRoll(HDC deviceContext, const RECT& client, const SequencerSnapshot& snapshot,
                   const ScheduledNote* previewNote)
{
    const PianoRollLayout layout = pianoRollLayout(client, snapshot);
    const RECT& plot = layout.plot;
    if (plot.right <= plot.left + 30 || plot.bottom <= plot.top + 30) {
        return;
    }

    HBRUSH background = CreateSolidBrush(kBackgroundColor);
    FillRect(deviceContext, &plot, background);
    DeleteObject(background);

    SetBkMode(deviceContext, TRANSPARENT);
    SetTextColor(deviceContext, kTextColor);

    const int lowestPitch = layout.lowestPitch;
    const int highestPitch = layout.highestPitch;
    const int pitchCount = layout.pitchCount;
    const int plotWidth = plot.right - plot.left;
    const int plotHeight = plot.bottom - plot.top;

    HPEN gridPen = CreatePen(PS_SOLID, 1, kGridColor);
    HPEN barPen = CreatePen(PS_SOLID, 1, kBarColor);
    HGDIOBJ originalPen = SelectObject(deviceContext, gridPen);
    HGDIOBJ originalFont = SelectObject(deviceContext, GetStockObject(DEFAULT_GUI_FONT));

    for (int tick = 0; tick <= 64; tick += 4) {
        const int x = plot.left + plotWidth * tick / 64;
        SelectObject(deviceContext, tick % 16 == 0 ? barPen : gridPen);
        MoveToEx(deviceContext, x, plot.top, nullptr);
        LineTo(deviceContext, x, plot.bottom);
        if (tick < 64 && tick % 16 == 0) {
            const std::wstring barLabel = std::to_wstring(tick / 16 + 1);
            TextOutW(deviceContext, x + 3, plot.top - 18, barLabel.c_str(),
                     static_cast<int>(barLabel.size()));
        }
    }

    SelectObject(deviceContext, gridPen);
    for (int pitch = lowestPitch; pitch <= highestPitch; ++pitch) {
        const int y = plot.bottom - (pitch - lowestPitch) * plotHeight / pitchCount;
        if (pitch % 12 == 0) {
            SelectObject(deviceContext, barPen);
            const auto label = pitchName(static_cast<std::uint8_t>(pitch));
            TextOutW(deviceContext, 6, y - 7, label.c_str(), static_cast<int>(label.size()));
        } else {
            SelectObject(deviceContext, gridPen);
        }
        MoveToEx(deviceContext, plot.left, y, nullptr);
        LineTo(deviceContext, plot.right, y);
    }

    HBRUSH noteBrush = CreateSolidBrush(kNoteColor);
    HBRUSH selectedNoteBrush = CreateSolidBrush(kSelectedNoteColor);
    HBRUSH resizeHandleBrush = CreateSolidBrush(kResizeHandleColor);
    HPEN resizeHandlePen = CreatePen(PS_SOLID, 1, kTextColor);
    const auto drawNote = [&](const ScheduledNote& note, HBRUSH brush) {
        const RECT noteRect = noteRectangle(layout, note);
        FillRect(deviceContext, &noteRect, brush);
        const int gripLeft = std::max(
            static_cast<int>(noteRect.left),
            static_cast<int>(noteRect.right) - kResizeHandleWidth);
        const RECT gripRect{gripLeft, noteRect.top, noteRect.right, noteRect.bottom};
        FillRect(deviceContext, &gripRect, resizeHandleBrush);
        const HGDIOBJ previousPen = SelectObject(deviceContext, resizeHandlePen);
        const int centerY = (noteRect.top + noteRect.bottom) / 2;
        for (int offset = 0; offset < 2; ++offset) {
            const int gripX = noteRect.right - 4 - offset * 3;
            MoveToEx(deviceContext, gripX, centerY - 3, nullptr);
            LineTo(deviceContext, gripX, centerY + 3);
        }
        SelectObject(deviceContext, previousPen);
    };
    for (std::size_t index = 0; index < snapshot.noteCount; ++index) {
        const auto& note = snapshot.notes[index];
        if (previewNote != nullptr && note.id == previewNote->id) {
            continue;
        }
        drawNote(note, noteBrush);
    }
    DeleteObject(noteBrush);
    if (previewNote != nullptr) {
        drawNote(*previewNote, selectedNoteBrush);
    }
    DeleteObject(selectedNoteBrush);
    DeleteObject(resizeHandleBrush);
    DeleteObject(resizeHandlePen);

    if (snapshot.phraseActive) {
        HPEN playheadPen = CreatePen(PS_SOLID, 2, kPlayheadColor);
        const HGDIOBJ previousPen = SelectObject(deviceContext, playheadPen);
        const int playheadX = plot.left + plotWidth * snapshot.playheadTick / 64;
        MoveToEx(deviceContext, playheadX, plot.top, nullptr);
        LineTo(deviceContext, playheadX, plot.bottom);
        SelectObject(deviceContext, previousPen);
        DeleteObject(playheadPen);
    }

    SelectObject(deviceContext, originalFont);
    SelectObject(deviceContext, originalPen);
    DeleteObject(gridPen);
    DeleteObject(barPen);
}

LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const auto* createData = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = static_cast<WindowState*>(createData->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
    }

    switch (message) {
    case WM_CREATE:
        createControls(window, *state);
        SetTimer(window, kRefreshTimerId, 33, nullptr);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wParam) == kScaleControlId && HIWORD(wParam) == CBN_SELCHANGE) {
            const auto selection = SendMessageW(state->scaleCombo, CB_GETCURSEL, 0, 0);
            if (state->callbacks.setScale &&
                !state->callbacks.setScale(selection == 0
                                               ? ScaleMode::Major
                                               : ScaleMode::NaturalMinor)) {
                showFeedback(*state, L"No se pudo enviar el cambio de escala.");
                SendMessageW(state->scaleCombo, CB_SETCURSEL,
                             state->snapshot.scale == ScaleMode::Major ? 0 : 1, 0);
            }
            SetFocus(window);
            return 0;
        }
        if (LOWORD(wParam) == kBpmApplyId && HIWORD(wParam) == BN_CLICKED) {
            wchar_t text[16] = {};
            GetWindowTextW(state->bpmEdit, text, static_cast<int>(std::size(text)));
            wchar_t* end = nullptr;
            const long bpm = std::wcstol(text, &end, 10);
            if (end == text || *end != L'\0' || bpm < 40 || bpm > 240) {
                showFeedback(*state, L"El BPM debe ser un entero entre 40 y 240.");
            } else if (!state->callbacks.setBpm ||
                       !state->callbacks.setBpm(static_cast<std::uint32_t>(bpm))) {
                showFeedback(*state, L"No se pudo enviar el cambio de BPM.");
            } else {
                showFeedback(*state, L"BPM solicitado; se aplicará al siguiente ciclo.",
                             kConfirmationDurationMs);
            }
            SetFocus(window);
            return 0;
        }
        if (LOWORD(wParam) == kRegenerateButtonId && HIWORD(wParam) == BN_CLICKED) {
            if (!state->callbacks.regenerateSequences ||
                !state->callbacks.regenerateSequences()) {
                showFeedback(*state, L"No se pudo solicitar una nueva semilla.");
            } else {
                showFeedback(*state,
                             L"Nueva semilla solicitada; se renuevan la base y todas las teclas.",
                             kConfirmationDurationMs);
            }
            SetFocus(window);
            return 0;
        }
        if (LOWORD(wParam) == kUndoButtonId && HIWORD(wParam) == BN_CLICKED) {
            if (!state->callbacks.undo || !state->callbacks.undo()) {
                showFeedback(*state, L"No se pudo solicitar Deshacer.");
            } else {
                showFeedback(*state, L"Deshacer solicitado.", kConfirmationDurationMs);
            }
            SetFocus(window);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN: {
        RECT client{};
        GetClientRect(window, &client);
        const auto layout = pianoRollLayout(client, state->snapshot);
        const int x = static_cast<short>(LOWORD(lParam));
        const int y = static_cast<short>(HIWORD(lParam));
        const POINT point{x, y};
        if (layout.plot.right <= layout.plot.left + 30 ||
            layout.plot.bottom <= layout.plot.top + 30 ||
            !PtInRect(&layout.plot, point)) {
            break;
        }

        for (std::size_t index = 0; index < state->snapshot.noteCount; ++index) {
            const auto& note = state->snapshot.notes[index];
            const RECT noteRect = noteRectangle(layout, note);
            if (!PtInRect(&noteRect, {x, y})) {
                continue;
            }

            state->editingNote = true;
            state->originalNote = note;
            state->previewNote = note;
            state->resizingNote = x >= noteRect.right - kResizeHandleWidth;
            state->dragTickOffset = tickAtX(layout, x) - note.startTick;
            state->dragPitchOffset = pitchAtY(layout, y) - note.pitch;
            state->resizeTickOffset =
                tickAtX(layout, x) - (note.startTick + note.durationTicks);
            SetCapture(window);
            return 0;
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if (state->editingNote && (wParam & MK_LBUTTON) != 0) {
            RECT client{};
            GetClientRect(window, &client);
            const auto layout = pianoRollLayout(client, state->snapshot);
            const int x = static_cast<short>(LOWORD(lParam));
            const int y = static_cast<short>(HIWORD(lParam));
            if (layout.plot.right <= layout.plot.left + 30 ||
                layout.plot.bottom <= layout.plot.top + 30) {
                return 0;
            }
            const int tick = tickAtX(layout, x);
            if (state->resizingNote) {
                const int targetEnd = tick - state->resizeTickOffset;
                const int duration = std::clamp(
                    targetEnd - state->previewNote.startTick, 1,
                    maximumDuration(state->snapshot, state->previewNote.id,
                                    state->previewNote.startTick));
                state->previewNote.durationTicks = static_cast<std::uint8_t>(duration);
            } else {
                const int newStart = std::clamp(tick - state->dragTickOffset, 0, 63);
                const int newPitch = std::clamp(
                    pitchAtY(layout, y) - state->dragPitchOffset, 0, 127);
                if (canMoveNote(state->snapshot, state->previewNote.id,
                                static_cast<std::uint8_t>(newStart),
                                state->previewNote.durationTicks)) {
                    state->previewNote.startTick = static_cast<std::uint8_t>(newStart);
                    state->previewNote.pitch = static_cast<std::uint8_t>(newPitch);
                }
            }
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        if (!state->editingNote) {
            RECT client{};
            GetClientRect(window, &client);
            const auto layout = pianoRollLayout(client, state->snapshot);
            const int x = static_cast<short>(LOWORD(lParam));
            const int y = static_cast<short>(HIWORD(lParam));
            bool overNote = false;
            for (std::size_t index = 0; index < state->snapshot.noteCount; ++index) {
                const RECT noteRect = noteRectangle(layout, state->snapshot.notes[index]);
                if (PtInRect(&noteRect, {x, y})) {
                    const bool overResizeHandle =
                        x >= noteRect.right - kResizeHandleWidth;
                    SetCursor(LoadCursorA(nullptr,
                                          overResizeHandle ? IDC_SIZEWE : IDC_SIZEALL));
                    overNote = true;
                    break;
                }
            }
            if (!overNote) {
                SetCursor(LoadCursorA(nullptr, IDC_ARROW));
            }
        }
        break;
    case WM_LBUTTONUP:
        if (state->editingNote) {
            const bool editPitch = state->previewNote.pitch != state->originalNote.pitch;
            const bool editPosition =
                state->previewNote.startTick != state->originalNote.startTick;
            const bool editDuration =
                state->previewNote.durationTicks != state->originalNote.durationTicks;
            if ((editPitch || editPosition || editDuration) &&
                (!state->callbacks.editNote ||
                 !state->callbacks.editNote(
                     state->snapshot.anchor, state->previewNote.id,
                     state->previewNote.startTick, state->previewNote.pitch,
                     state->previewNote.durationTicks, editPitch, editPosition,
                     editDuration))) {
                showFeedback(*state, L"No se pudo aplicar la edición de la nota.");
            }
            state->editingNote = false;
            ReleaseCapture();
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_KEYDOWN: {
        if (wParam == VK_ESCAPE) {
            DestroyWindow(window);
            return 0;
        }
        if (wParam == '1' || wParam == '2') {
            const std::size_t scaleIndex = wParam == '1' ? 0U : 1U;
            if (!state->scaleKeysDown[scaleIndex]) {
                state->scaleKeysDown[scaleIndex] = true;
                SendMessageW(state->scaleCombo, CB_SETCURSEL, scaleIndex, 0);
                if (state->callbacks.setScale &&
                    !state->callbacks.setScale(scaleIndex == 0
                                                   ? ScaleMode::Major
                                                   : ScaleMode::NaturalMinor)) {
                    showFeedback(*state, L"No se pudo enviar el cambio de escala.");
                }
            }
            return 0;
        }
        const auto keyPosition = std::find(kNoteKeys.begin(), kNoteKeys.end(),
                                           static_cast<WORD>(wParam));
        if (keyPosition != kNoteKeys.end()) {
            const auto noteIndex = static_cast<std::size_t>(keyPosition - kNoteKeys.begin());
            if (!state->noteKeysDown[noteIndex]) {
                state->noteKeysDown[noteIndex] = true;
                if (!state->callbacks.noteOn ||
                    !state->callbacks.noteOn(static_cast<std::uint8_t>(60 + noteIndex))) {
                    state->noteKeysDown[noteIndex] = false;
                    showFeedback(*state, L"No se pudo enviar la nota al reproductor.");
                }
            }
            return 0;
        }
        break;
    }
    case WM_KEYUP:
        if (wParam == '1') {
            state->scaleKeysDown[0] = false;
            return 0;
        }
        if (wParam == '2') {
            state->scaleKeysDown[1] = false;
            return 0;
        }
        for (std::size_t index = 0; index < kNoteKeys.size(); ++index) {
            if (wParam == kNoteKeys[index] && state->noteKeysDown[index]) {
                state->noteKeysDown[index] = false;
                if (state->callbacks.noteOff &&
                    !state->callbacks.noteOff(static_cast<std::uint8_t>(60 + index))) {
                    showFeedback(*state, L"No se pudo enviar la liberación de la tecla.");
                }
                return 0;
            }
        }
        break;
    case WM_KILLFOCUS:
        releasePressedKeys(*state);
        state->editingNote = false;
        return 0;
    case WM_CAPTURECHANGED:
        if (state->editingNote && reinterpret_cast<HWND>(lParam) != window) {
            state->editingNote = false;
            InvalidateRect(window, nullptr, FALSE);
        }
        break;
    case WM_TIMER:
        if (wParam == kRefreshTimerId) {
            if (state->callbacks.snapshot) {
                state->snapshot = state->callbacks.snapshot();
            }
            EnableWindow(state->undoButton, state->snapshot.canUndo ? TRUE : FALSE);
            if (state->callbacks.audioFinished && state->callbacks.audioFinished() &&
                state->callbacks.audioSucceeded && !state->callbacks.audioSucceeded()) {
                if (!state->audioErrorShown) {
                    state->audioErrorShown = true;
                    showFeedback(*state, L"Error de WASAPI. Revisa el mensaje de la consola.", 0);
                    MessageBeep(MB_ICONERROR);
                }
            } else if (state->snapshot.phraseActive) {
                std::wstring text = L"Ancla: " + pitchName(state->snapshot.anchor);
                text += L" | Contexto: " + pitchName(state->snapshot.baseTonic);
                text += state->snapshot.scale == ScaleMode::Major
                    ? L" | Mayor/jónico"
                    : L" | Menor natural/eólico";
                text += L" | BPM: " + std::to_wstring(state->snapshot.bpm);
                if (state->snapshot.bpmPending) {
                    text += L" → " + std::to_wstring(state->snapshot.pendingBpm);
                }
                setLiveStatus(*state, text);
            } else {
                setLiveStatus(*state, L"Mantén una tecla para iniciar la secuencia.");
            }
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC deviceContext = BeginPaint(window, &paint);
        RECT client{};
        GetClientRect(window, &client);
        HBRUSH background = CreateSolidBrush(kBackgroundColor);
        FillRect(deviceContext, &client, background);
        DeleteObject(background);
        drawPianoRoll(deviceContext, client, state->snapshot,
                      state->editingNote ? &state->previewNote : nullptr);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        KillTimer(window, kRefreshTimerId);
        releasePressedKeys(*state);
        if (state->callbacks.requestStop) {
            state->callbacks.requestStop();
        }
        PostQuitMessage(0);
        return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        break;
    default:
        break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

} // namespace

int runWin32SequencerWindow(HINSTANCE instance, const Win32WindowCallbacks& callbacks)
{
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = windowProcedure;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = kWindowClassName;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (RegisterClassW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        MessageBoxW(nullptr, L"No se pudo registrar la ventana del secuenciador.",
                    L"Secuenciador MIDI", MB_ICONERROR | MB_OK);
        return 1;
    }

    WindowState state;
    state.callbacks = callbacks;
    if (callbacks.snapshot) {
        state.snapshot = callbacks.snapshot();
    }
    HWND window = CreateWindowExW(
        0, kWindowClassName, L"Secuenciador MIDI - Prototipo",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1040, 720,
        nullptr, nullptr, instance, &state);
    if (window == nullptr) {
        MessageBoxW(nullptr, L"No se pudo crear la ventana del secuenciador.",
                    L"Secuenciador MIDI", MB_ICONERROR | MB_OK);
        return 1;
    }

    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    SetFocus(window);

    MSG message{};
    int result = 0;
    while ((result = static_cast<int>(GetMessageW(&message, nullptr, 0, 0))) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return result < 0 ? 1 : static_cast<int>(message.wParam);
}

} // namespace secuenciador
