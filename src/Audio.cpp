#include <cstdint>
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include "Audio.h"
#include <stdexcept>

// Free function matching miniaudio's callback signature
static void DataCallback(ma_device* pDevice, void* pOutput, const void* /*pInput*/, ma_uint32 frameCount)
{
  // get pointers
  auto* audio = static_cast<Audio*>(pDevice->pUserData);
  auto* out = static_cast<float*>(pOutput);

  if (!audio->IsBeeping())
  {
    for (ma_uint32 i = 0; i < frameCount; i++)
    {
      // silent
      out[i] = 0.0f;
    }
    return;
  }

  constexpr uint32_t halfPeriod = 44100 / (440 * 2); // ~50 samples up, down
  constexpr float amplitude = 0.12f;

  for (ma_uint32 i = 0; i < frameCount; i++)
  {
    uint32_t idx = audio->NextSampleIndex();
    out[i] = ((idx / halfPeriod) % 2 == 0) ? amplitude : -amplitude;
  }
}

Audio::Audio()
{
  auto* maDev = new ma_device{};
  device = maDev;

  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format = ma_format_f32;
  config.playback.channels = 1;
  config.sampleRate = 44100;
  config.dataCallback = DataCallback;
  config.pUserData = this;
  
  if (ma_device_init(nullptr, &config, maDev) != MA_SUCCESS)
  {
    delete maDev;
    throw std::runtime_error("Failed to initialize audio device.");
  }

  if (ma_device_start(maDev) != MA_SUCCESS)
  {
    ma_device_uninit(maDev);
    delete maDev;
    throw std::runtime_error("Failed to start audio device");
  }
}

Audio::~Audio()
{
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

