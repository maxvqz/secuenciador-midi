#include "wasapi_output.hpp"

#include <initguid.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <mmreg.h>
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace secuenciador {

namespace {

constexpr REFERENCE_TIME kBufferDuration = 1'000'000;

template <typename T> class ComPointer {
  public:
    ComPointer() = default;
    ComPointer(const ComPointer &) = delete;
    ComPointer &operator=(const ComPointer &) = delete;

    ~ComPointer() {
        reset();
    }

    T **put() {
        reset();
        return &value_;
    }

    T *get() const {
        return value_;
    }

    T *operator->() const {
        return value_;
    }

  private:
    void reset() {
        if (value_ != nullptr) {
            value_->Release();
            value_ = nullptr;
        }
    }

    T *value_ = nullptr;
};

class ComRuntime {
  public:
    ComRuntime() : result_(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) {}

    ~ComRuntime() {
        if (SUCCEEDED(result_)) {
            CoUninitialize();
        }
    }

    HRESULT result() const {
        return result_;
    }

  private:
    HRESULT result_;
};

class EventHandle {
  public:
    explicit EventHandle(HANDLE value) : value_(value) {}

    EventHandle(const EventHandle &) = delete;
    EventHandle &operator=(const EventHandle &) = delete;

    ~EventHandle() {
        if (value_ != nullptr) {
            CloseHandle(value_);
        }
    }

    HANDLE get() const {
        return value_;
    }

  private:
    HANDLE value_;
};

class AudioClientStopGuard {
  public:
    explicit AudioClientStopGuard(IAudioClient *client) : client_(client) {}

    ~AudioClientStopGuard() {
        if (started_) {
            client_->Stop();
        }
    }

    void markStarted() {
        started_ = true;
    }

    void markStopped() {
        started_ = false;
    }

  private:
    IAudioClient *client_;
    bool started_ = false;
};

struct CoTaskMemoryDeleter {
    void operator()(WAVEFORMATEX *value) const {
        CoTaskMemFree(value);
    }
};

enum class SampleEncoding { Float32, Pcm16 };

bool reportHresult(const char *operation, HRESULT result) {
    std::cerr << operation << " falló (HRESULT 0x" << std::hex << static_cast<unsigned long>(result)
              << ").\n";
    return false;
}

bool reportLastError(const char *operation) {
    std::cerr << operation << " falló (error de Windows "
              << static_cast<unsigned long>(GetLastError()) << ").\n";
    return false;
}

bool isWaveSubformat(const GUID &guid, WORD formatTag) {
    constexpr BYTE kSubformatTail[] = {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71};
    return guid.Data1 == formatTag && guid.Data2 == 0x0000 && guid.Data3 == 0x0010 &&
           std::equal(std::begin(kSubformatTail), std::end(kSubformatTail), guid.Data4);
}

bool getSampleEncoding(const WAVEFORMATEX *format, SampleEncoding &encoding) {
    WORD formatTag = format->wFormatTag;
    if (formatTag == WAVE_FORMAT_EXTENSIBLE) {
        const auto *extensible = reinterpret_cast<const WAVEFORMATEXTENSIBLE *>(format);
        if (extensible->Samples.wValidBitsPerSample != 0 &&
            extensible->Samples.wValidBitsPerSample != format->wBitsPerSample) {
            return false;
        }

        if (isWaveSubformat(extensible->SubFormat, WAVE_FORMAT_IEEE_FLOAT)) {
            formatTag = WAVE_FORMAT_IEEE_FLOAT;
        } else if (isWaveSubformat(extensible->SubFormat, WAVE_FORMAT_PCM)) {
            formatTag = WAVE_FORMAT_PCM;
        } else {
            return false;
        }
    }

    if (formatTag == WAVE_FORMAT_IEEE_FLOAT && format->wBitsPerSample == 32) {
        encoding = SampleEncoding::Float32;
        return true;
    }
    if (formatTag == WAVE_FORMAT_PCM && format->wBitsPerSample == 16) {
        encoding = SampleEncoding::Pcm16;
        return true;
    }
    return false;
}

void copyToDeviceFormat(const float *samples, BYTE *deviceBuffer, std::size_t sampleCount,
                        SampleEncoding encoding) {
    if (encoding == SampleEncoding::Float32) {
        std::copy_n(samples, sampleCount, reinterpret_cast<float *>(deviceBuffer));
        return;
    }

    auto *pcmSamples = reinterpret_cast<std::int16_t *>(deviceBuffer);
    for (std::size_t index = 0; index < sampleCount; ++index) {
        const float sample = std::clamp(samples[index], -1.0F, 1.0F);
        pcmSamples[index] = static_cast<std::int16_t>(sample * 32767.0F);
    }
}

bool waitForAudioEvent(HANDLE eventHandle) {
    const DWORD result = WaitForSingleObject(eventHandle, 2000);
    if (result == WAIT_OBJECT_0) {
        return true;
    }
    if (result == WAIT_FAILED) {
        return reportLastError("Esperar el buffer de audio");
    }
    std::cerr << "WASAPI no entregó un buffer de audio a tiempo.\n";
    return false;
}

} // namespace

bool runWasapiAudioOutput(const AudioRenderCallback &render) {
    if (!render) {
        std::cerr << "No se configuró el renderizador de audio.\n";
        return false;
    }

    ComRuntime comRuntime;
    if (FAILED(comRuntime.result())) {
        return reportHresult("Inicializar COM", comRuntime.result());
    }

    ComPointer<IMMDeviceEnumerator> enumerator;
    HRESULT result =
        CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL, IID_IMMDeviceEnumerator,
                         reinterpret_cast<void **>(enumerator.put()));
    if (FAILED(result)) {
        return reportHresult("Crear enumerador de dispositivos de audio", result);
    }

    ComPointer<IMMDevice> device;
    result = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, device.put());
    if (FAILED(result)) {
        return reportHresult("Encontrar el dispositivo de audio predeterminado", result);
    }

    ComPointer<IAudioClient> audioClient;
    result = device->Activate(IID_IAudioClient, CLSCTX_ALL, nullptr,
                              reinterpret_cast<void **>(audioClient.put()));
    if (FAILED(result)) {
        return reportHresult("Activar el cliente WASAPI", result);
    }
    AudioClientStopGuard stopGuard(audioClient.get());

    WAVEFORMATEX *rawFormat = nullptr;
    result = audioClient->GetMixFormat(&rawFormat);
    if (FAILED(result)) {
        return reportHresult("Obtener el formato de audio del dispositivo", result);
    }
    std::unique_ptr<WAVEFORMATEX, CoTaskMemoryDeleter> format(rawFormat);

    SampleEncoding encoding;
    if (format->nChannels == 0 || format->nSamplesPerSec == 0 ||
        !getSampleEncoding(format.get(), encoding)) {
        std::cerr
            << "Formato WASAPI no compatible: se requiere PCM de 16 bits o float de 32 bits.\n";
        return false;
    }

    result = audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
                                     kBufferDuration, 0, format.get(), nullptr);
    if (FAILED(result)) {
        return reportHresult("Inicializar el stream WASAPI", result);
    }

    EventHandle audioEvent(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    if (audioEvent.get() == nullptr) {
        return reportLastError("Crear el evento de audio");
    }
    result = audioClient->SetEventHandle(audioEvent.get());
    if (FAILED(result)) {
        return reportHresult("Configurar el evento de audio", result);
    }

    ComPointer<IAudioRenderClient> renderClient;
    result = audioClient->GetService(IID_IAudioRenderClient,
                                     reinterpret_cast<void **>(renderClient.put()));
    if (FAILED(result)) {
        return reportHresult("Obtener el cliente de renderizado WASAPI", result);
    }

    UINT32 bufferFrameCount = 0;
    result = audioClient->GetBufferSize(&bufferFrameCount);
    if (FAILED(result)) {
        return reportHresult("Obtener el tamaño del buffer WASAPI", result);
    }
    if (bufferFrameCount == 0) {
        std::cerr << "WASAPI devolvió un buffer vacío.\n";
        return false;
    }

    std::vector<float> samples(static_cast<std::size_t>(bufferFrameCount) * format->nChannels);
    result = audioClient->Start();
    if (FAILED(result)) {
        return reportHresult("Iniciar el stream WASAPI", result);
    }
    stopGuard.markStarted();

    std::uint64_t firstFrame = 0;
    bool running = true;
    while (running) {
        if (!waitForAudioEvent(audioEvent.get())) {
            return false;
        }

        UINT32 padding = 0;
        result = audioClient->GetCurrentPadding(&padding);
        if (FAILED(result)) {
            return reportHresult("Consultar el buffer WASAPI", result);
        }
        if (padding > bufferFrameCount) {
            std::cerr << "WASAPI devolvió un padding mayor que el buffer disponible.\n";
            return false;
        }

        const UINT32 availableFrames = bufferFrameCount - padding;
        if (availableFrames == 0) {
            continue;
        }

        BYTE *deviceBuffer = nullptr;
        result = renderClient->GetBuffer(availableFrames, &deviceBuffer);
        if (FAILED(result)) {
            return reportHresult("Solicitar un buffer WASAPI", result);
        }

        running = render(samples.data(), availableFrames, format->nSamplesPerSec, format->nChannels,
                         firstFrame);
        if (!running) {
            std::fill_n(samples.data(),
                        static_cast<std::size_t>(availableFrames) * format->nChannels, 0.0F);
        }
        copyToDeviceFormat(samples.data(), deviceBuffer,
                           static_cast<std::size_t>(availableFrames) * format->nChannels, encoding);

        result = renderClient->ReleaseBuffer(availableFrames, 0);
        if (FAILED(result)) {
            return reportHresult("Enviar el buffer WASAPI", result);
        }
        firstFrame += availableFrames;
    }

    for (;;) {
        UINT32 padding = 0;
        result = audioClient->GetCurrentPadding(&padding);
        if (FAILED(result)) {
            return reportHresult("Esperar a que termine el audio", result);
        }
        if (padding == 0) {
            break;
        }
        if (!waitForAudioEvent(audioEvent.get())) {
            return false;
        }
    }

    result = audioClient->Stop();
    stopGuard.markStopped();
    if (FAILED(result)) {
        return reportHresult("Detener el stream WASAPI", result);
    }

    return true;
}

} // namespace secuenciador
