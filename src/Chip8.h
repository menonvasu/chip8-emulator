#pragma once
#include <cstdint>
#include <random>

class Chip8 {
public:
  // Constructor
  Chip8();

  // loads contents of ROM file
  void LoadROM(char const *filename);

  uint8_t keypad[16]{};
  uint32_t video[64 * 32]{};

private:
  uint8_t registers[16]{};
  uint8_t memory[4096]{};
  uint16_t index{};
  uint16_t pc{};
  uint16_t stack[16]{};
  uint8_t sp{};
  uint8_t delayTimer{};
  uint8_t soundTimer{};
  uint16_t opcode{};

  std::default_random_engine randGen;
  std::uniform_int_distribution<int> randByte;
};
