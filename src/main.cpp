#include "Chip8.h"
#include "Platform.h"
#include "Audio.h"
#include <chrono>
#include <iostream>
#include "imgui.h"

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
  auto lastTimerTime = lastCycleTime;
  constexpr float timerIntervalMS = 1000.0f / 60.0f; //16.67 ms ~60Hz

  bool paused = false;
  bool stepOnce = false;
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
      audio.SetBeeping(false);
    }

    // get current time and delta time
    auto currentTime = std::chrono::high_resolution_clock::now();

    // CPU clock
    float cycleDt = std::chrono::duration<float, std::chrono::milliseconds::period>(currentTime - lastCycleTime).count();
    
    if (!paused)
    {
      if (cycleDt > cycleDelay)
      {
        // update last cycle time based on difference
        lastCycleTime = currentTime; 
        chip8.Cycle();
      }
    }
    else if (stepOnce)
    {
      chip8.Cycle();
      stepOnce = false;
    }

    // 60Hz hardware clock (Timers, Sound, Display)
    float timerDt = std::chrono::duration<float, std::chrono::milliseconds::period>(currentTime - lastTimerTime).count();
    if (timerDt >= timerIntervalMS)
    {
      lastTimerTime = currentTime;
  
      if (chip8.delayTimer > 0) --chip8.delayTimer;
      if (chip8.soundTimer > 0) --chip8.soundTimer;

      audio.SetBeeping(chip8.soundTimer > 0);
      platform.Update(chip8.video, videoPitch, [&]() {
        ImGui::Begin("CPU Inspector");
        
        // Execution controls
        if (ImGui::Button(paused ? "Resume" : "Pause"))
        {
          paused = !paused;
          if (paused) audio.SetBeeping(false);
        }
        ImGui::SameLine();
        if (ImGui::Button("Step") && paused)
        {
          stepOnce = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset"))
        {
          chip8.Reset();
          chip8.LoadROM(romFilename);
          audio.SetBeeping(false);
        }

        ImGui::SliderInt("Cycle Delay (ms)", &cycleDelay, 1, 20);
        ImGui::Separator();

        // Special Registers
        ImGui::Text("Opcode: 0x%04X   PC: 0x%04X   I: 0x%04X", chip8.GetOpcode(), chip8.GetPC(), chip8.GetIndex());
        ImGui::Text(  "SP: 0x%02X         DT: %3u      ST: %3u", chip8.GetSP(), chip8.delayTimer, chip8.soundTimer);
        ImGui::Separator();

        // General Purpose Registers
        for (int i = 0; i < 8; ++i)
        {
          ImGui::Text("V%X: 0x%02X (%3u)    |    V%X: 0x%02X (%3u)",
              i, chip8.GetRegister(i), chip8.GetRegister(i), 
              i + 8, chip8.GetRegister(i + 8), chip8.GetRegister(i + 8));
        }

        ImGui::End();
      });
    }
  }

  return 0;
} 

