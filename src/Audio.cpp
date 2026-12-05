// Compile its c implementation here
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include "Audio.h"
#include <stdexcept>

// Background audio callback for windows audio thread
static void DataCallback(ma_device* pDevice, void* pOutput, const void* /*pInput*/, ma_uint32 frameCount)
{
  // get pointers
  auto* audio = static_cast<Audio*>(pDevice->pUserData);
  auto* out = static_cast<float*>(pOutput);

  // if sound timer == 0, fill buffer with 0.0f(silence) and return early
  if (!audio->IsBeeping())
  {
    for (ma_uint32 i = 0; i < frameCount; i++)
    {
      out[i] = 0.0f;
    }
    return;
  }

  constexpr uint32_t halfPeriod = 44100 / (440 * 2); // ~50 samples high, low
  constexpr float amplitude = 0.12f; // volume level
  
  // generate square wave sample by sample
  for (ma_uint32 i = 0; i < frameCount; i++)
  {
    uint32_t idx = audio->NextSampleIndex();
    out[i] = ((idx / halfPeriod) % 2 == 0) ? amplitude : -amplitude; // flip every 50 samples
  }
}

Audio::Audio()
{
  // allocate miniaudio device struct on heap
  auto* maDev = new ma_device{};
  device = maDev;

  // config audio stream
  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format = ma_format_f32;
  config.playback.channels = 1;
  config.sampleRate = 44100;
  config.dataCallback = DataCallback;
  config.pUserData = this;
 
  // WASAPI
  if (ma_device_init(nullptr, &config, maDev) != MA_SUCCESS)
  {
    delete maDev;
    throw std::runtime_error("Failed to initialize audio device.");
  }

  // start background audio thread
  if (ma_device_start(maDev) != MA_SUCCESS)
  {
    ma_device_uninit(maDev);
    delete maDev;
    throw std::runtime_error("Failed to start audio device");
  }
}

Audio::~Audio()
{
  // stop background audio thread and free device
  auto* maDev = static_cast<ma_device*>(device);
  if (maDev)
  {
    ma_device_uninit(maDev);
    delete maDev;
  }
}

void Audio::SetBeeping(bool active)
{
  isBeeping.store(active, std::memory_order_relaxed);
}

bool Audio::IsBeeping() const
{
  return isBeeping.load(std::memory_order_relaxed);
}

uint32_t Audio::NextSampleIndex()
{
  return sampleIndex++;
}

