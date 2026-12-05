#pragma once

#include <atomic>
#include <cstdint>

class Audio
{
public:
  Audio();
  ~Audio();

  // call each frame with chip8.soundTimer > 0 
  void SetBeeping(bool active);
  bool IsBeeping() const;
  uint32_t NextSampleIndex();

private:
  std::atomic<bool> isBeeping{false};
  uint32_t sampleIndex{0};
  void* device{nullptr}; // Opaque pointer to ma_device
};



