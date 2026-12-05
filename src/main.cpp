#include "Chip8.h"
#include "Platform.h"
#include "Audio.h"
#include <chrono>
#include <iostream>

// argv contains scale (sf), delay, rom file
int main(int argc, char* argv[]) {
  if (argc != 4)
  {
    std::cerr << "Usage: " << argv[0] << " <Scale> <Delay> <ROM>\n";
    std::exit(EXIT_FAILURE);
  }

  int videoScale = std::stoi(argv[1]);
  int cycleDelay = std::stoi(argv[2]);
  char const* romFilename = argv[3];

  // instatiate platform
  Platform platform("Chip-8 Emulator", VIDEO_WIDTH * videoScale, VIDEO_HEIGHT * videoScale, VIDEO_WIDTH, VIDEO_HEIGHT);
  Audio audio;

  Chip8 chip8;
  chip8.LoadROM(romFilename);

  int videoPitch = sizeof(chip8.video[0]) * VIDEO_WIDTH;
  
  // get last cycle time
  auto lastCycleTime = std::chrono::high_resolution_clock::now();
  bool quit = false;

  while (!quit)
  {
    // quit on input
    bool reset = false;
    quit = platform.ProcessInput(chip8.keypad, reset);

    if (reset)
    {
      chip8.Reset();
      chip8.LoadROM(romFilename);
    }

    // get current time and delta time
    auto currentTime = std::chrono::high_resolution_clock::now();
    float dt = std::chrono::duration<float, std::chrono::milliseconds::period>(currentTime - lastCycleTime).count();

    if (dt > cycleDelay)
    {
      // update last cycle time based on difference
      lastCycleTime = currentTime;
 
      chip8.Cycle();

      audio.SetBeeping(chip8.soundTimer > 0);

      platform.Update(chip8.video, videoPitch);
    }
  }

  return 0;
} 

