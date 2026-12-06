#include "Chip8.h"
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <random>

const unsigned int START_ADDRESS = 0x200;
const unsigned int FONTSET_SIZE = 80;
const unsigned int FONTSET_START_ADDRESS = 0x50;

uint8_t fontset[FONTSET_SIZE] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

void Chip8::LoadROM(char const *filename) {
  // Open file as stream of binary; move file pointer to end
  std::ifstream file(filename, std::ios::binary | std::ios::ate);

  if (file.is_open()) {
    // Get size of file and allocate buffer
    std::streampos size = file.tellg();
    char *buffer = new char[size];

    // Fill buffer
    file.seekg(0, std::ios::beg);
    file.read(buffer, size);
    file.close();

    // Load ROM contents into chip8 memory
    for (long i = 0; i < size; ++i) {
      memory[START_ADDRESS + i] = buffer[i];
    }

    // Free buffer
    delete[] buffer;
  }
}

Chip8::Chip8()
    : randGen(std::chrono::system_clock::now().time_since_epoch().count()) {
  // Initialize PC
  pc = START_ADDRESS;

  // Load fonts into memory
  for (unsigned int i = 0; i < FONTSET_SIZE; ++i) {
    memory[FONTSET_START_ADDRESS + i] = fontset[i];
  }

  // Initialize RNG
  randByte = std::uniform_int_distribution<int>(0, 255U);

  // Set up function pointer table
  table[0x0] = &Chip8::Table0;
  table[0x1] = &Chip8::OP_1nnn;
  table[0x2] = &Chip8::OP_2nnn;
  table[0x3] = &Chip8::OP_3xkk;
  table[0x4] = &Chip8::OP_4xkk;
  table[0x5] = &Chip8::OP_5xy0;
  table[0x6] = &Chip8::OP_6xkk;
  table[0x7] = &Chip8::OP_7xkk;
  table[0x8] = &Chip8::Table8;
  table[0x9] = &Chip8::OP_9xy0;
  table[0xA] = &Chip8::OP_Annn;
  table[0xB] = &Chip8::OP_Bnnn;
  table[0xC] = &Chip8::OP_Cxkk;
  table[0xD] = &Chip8::OP_Dxyn;
  table[0xE] = &Chip8::TableE;
  table[0xF] = &Chip8::TableF;

  // Defensive: Initialize val to null 
  for (size_t i = 0; i < 0xE; i++)
  {
    table0[i] = &Chip8::OP_NULL;
    table8[i] = &Chip8::OP_NULL;
    tableE[i] = &Chip8::OP_NULL;
  }
  
  // sort out the rest of the codes
  table0[0x0] = &Chip8::OP_00E0;
  table0[0xE] = &Chip8::OP_00EE;

  table8[0x0] = &Chip8::OP_8xy0;
  table8[0x1] = &Chip8::OP_8xy1;
  table8[0x2] = &Chip8::OP_8xy2;
  table8[0x3] = &Chip8::OP_8xy3;
  table8[0x4] = &Chip8::OP_8xy4;
  table8[0x5] = &Chip8::OP_8xy5;
  table8[0x6] = &Chip8::OP_8xy6;
  table8[0x7] = &Chip8::OP_8xy7;
  table8[0xE] = &Chip8::OP_8xyE;

  tableE[0x1] = &Chip8::OP_ExA1;
  tableE[0xE] = &Chip8::OP_Ex9E;

  for (size_t i = 0; i <= 0x65; i++)
  {
    tableF[i] = &Chip8::OP_NULL;
  }

  tableF[0x07] = &Chip8::OP_Fx07;
  tableF[0x0A] = &Chip8::OP_Fx0A;
  tableF[0x15] = &Chip8::OP_Fx15;
  tableF[0x18] = &Chip8::OP_Fx18;
  tableF[0x1E] = &Chip8::OP_Fx1E;
  tableF[0x29] = &Chip8::OP_Fx29;
  tableF[0x33] = &Chip8::OP_Fx33;
  tableF[0x55] = &Chip8::OP_Fx55;
  tableF[0x65] = &Chip8::OP_Fx65;
}

void Chip8::Table0()
{
  (this->*table0[opcode & 0x000Fu])();
}

void Chip8::Table8()
{
  (this->*table8[opcode & 0x000Fu])();
}

void Chip8::TableE()
{
  (this->*tableE[opcode & 0x000Fu])();
}

void Chip8::TableF()
{
  (this->*tableF[opcode & 0x00FFu])();
}

void Chip8::Cycle()
{
  // Fetch
  opcode = (memory[pc] << 8u) | memory[pc + 1];

  // Increment PC
  pc += 2;

  // Decode and execute
  (this->*table[(opcode & 0xF000) >> 12u])();
}

void Chip8::Reset()
{
  pc = START_ADDRESS;
  opcode = 0;
  index = 0;
  sp = 0;
  delayTimer = 0;
  soundTimer = 0;

  std::memset(registers, 0, sizeof(registers));
  std::memset(stack, 0, sizeof(stack));
  std::memset(keypad, 0, sizeof(keypad));
  std::memset(video, 0, sizeof(video));
}

// ------------------------ Instructions ------------------------------

void Chip8::OP_NULL() {}

void Chip8::OP_00E0() {
  // set video mem to 0(clear)
  memset(video, 0, sizeof(video));
}

void Chip8::OP_00EE() {
  // subtract 1 from sp and set pc to address at top of stack
  --sp;
  pc = stack[sp];
}

void Chip8::OP_1nnn() {
  // jump to location nnn
  uint16_t address = opcode & 0x0FFFu;
  pc = address;
}

void Chip8::OP_2nnn() {
  // call subroutine at nnn
  uint16_t address = opcode & 0x0FFFu;

  stack[sp] = pc;
  ++sp;
  pc = address;
}

void Chip8::OP_3xkk() {
  // skip next instruction (pc+=2) if Vx == kk
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x00FFu;

  if (registers[Vx] == byte) {
    pc += 2;
  }
}

void Chip8::OP_4xkk() {
  // skip next instruction if Vx != kk
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x00FFu;

  if (registers[Vx] != byte) {
    pc += 2;
  }
}

void Chip8::OP_5xy0()
{
  // skip next instruction if Vx == Vy
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  if (registers[Vx] == registers[Vy])
  {
    pc += 2;
  }
}

void Chip8::OP_6xkk()
{
  // set Vx = kk
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x00FFu;

  registers[Vx] = byte;
}

void Chip8::OP_7xkk()
{
  // Set Vx = Vx + kk
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x00FFu;

  registers[Vx] += byte;
}

void Chip8::OP_8xy0()
{
  // Set Vx = Vy
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  registers[Vx] = registers[Vy];
}

void Chip8::OP_8xy1()
{
  // Set Vx = Vx 0R Vy
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  registers[Vx] |= registers[Vy];
  registers[0xF] = 0;
}

void Chip8::OP_8xy2()
{
  // Set Vx = Vx AND Vy
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  registers[Vx] &= registers[Vy];
  registers[0xF] = 0;
}

void Chip8::OP_8xy3()
{
  // Set Vx = Vx XOR Vy
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  registers[Vx] ^= registers[Vy];
  registers[0xF] = 0;
}

void Chip8::OP_8xy4()
{
  // Set Vx = Vx + Vy, set VF = carry, only lowest 8 bits are kept in Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint16_t sum = registers[Vx] + registers[Vy];
  uint8_t carry = (sum > 255u) ? 1 : 0;

  registers[Vx] = sum & 0xFFu;
  registers[0xF] = carry;
}

void Chip8::OP_8xy5()
{
  // If Vx > Vy, VF = 1, otherwise 0. Vy is then subtracted from Vx, and result stored in Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t notBorrow = (registers[Vx] >= registers[Vy]) ? 1 : 0;

  registers[Vx] -= registers[Vy];
  registers[0xF] = notBorrow;
}

void Chip8::OP_8xy6()
{
  // If the least significant bit of Vx is 1, then VF is set to 1, otherwise 0. Then Vx is divided by 2
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t lsb = registers[Vy] & 0x1u;
    
  registers[Vx] = registers[Vy] >> 1;
  registers[0xF] = lsb;
}

void Chip8::OP_8xy7()
{
  // If Vy > Vx, then VF is set to 1, otherwise 0. Then Vx is subtracted from Vy, and result is stored in Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t notBorrow = (registers[Vy] >= registers[Vx]) ? 1 : 0;

  registers[Vx] = registers[Vy] - registers[Vx];
  registers[0xF] = notBorrow;
}

void Chip8::OP_8xyE()
{
  // If the most significant bit of Vx is 1, then VF is set to 1, otherwise 0. Then Vx is multiplied by 2
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t msb = (registers[Vy] & 0x80u) >> 7u;

  registers[Vx] = registers[Vy] << 1;
  registers[0xF] = msb;
}

void Chip8::OP_9xy0()
{
  // Skip next instruction if Vx != Vy
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  if (registers[Vx] != registers[Vy])
  {
    pc += 2;
  }
}

void Chip8::OP_Annn()
{
  // Set I = nnn
  uint16_t address = opcode & 0x0FFFu;

  index = address;
}

void Chip8::OP_Bnnn()
{
  // Jump to location nnn + V0
  uint16_t address = opcode & 0x0FFFu;

  pc = registers[0] + address;
}

void Chip8::OP_Cxkk()
{
  // Set Vx = random byte AND kk
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x00FFu;

  registers[Vx] = randByte(randGen) & byte;
}

void Chip8::OP_Dxyn()
{
  // Display n-byte sprite starting at memory location I at (Vx, Vy), set VF = collision
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;
  uint8_t height = opcode & 0x000Fu;

  // Wrap if going beyond screen boundaries
  uint8_t xPos = registers[Vx] % VIDEO_WIDTH;
  uint8_t yPos = registers[Vy] % VIDEO_HEIGHT;

  registers[0xF] = 0;

  for (unsigned int row = 0; row < height; ++row)
  {
    uint8_t spriteByte = memory[index + row];

    for (unsigned int col = 0; col < 8; ++col)
    {
      uint8_t spritePixel = spriteByte & (0x80u >> col);

      unsigned int drawX = xPos + col;
      unsigned int drawY = yPos + row;

      if (drawX >= VIDEO_WIDTH || drawY >= VIDEO_HEIGHT)
      {
        continue;
      }
      uint32_t* screenPixel = &video[drawY * VIDEO_WIDTH + drawX];

      // Sprite pixel is on
      if (spritePixel)
      {
        // Screen pixel also on - collision
        if (*screenPixel == 0xFFFFFFFF)
        {
          registers[0xF] = 1;
        }

        // XOR with sprite pixel
        *screenPixel ^= 0xFFFFFFFF;
      }
    }
  }
}

void Chip8::OP_Ex9E()
{
  // Skip next instruction if key with value of Vx is pressed
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  
  uint8_t key = registers[Vx];

  if (keypad[key])
  {
    pc += 2;
  }
}

void Chip8::OP_ExA1()
{
  // Skip next instruction if key with value of Vx is not pressed
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  uint8_t key = registers[Vx];

  if (!keypad[key])
  {
    pc += 2;
  }
}

void Chip8::OP_Fx07()
{
  // Set Vx = delay timer value
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  registers[Vx] = delayTimer;
}

void Chip8::OP_Fx0A()
{
  // Wait for key press, store the value of the key in Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  for (uint8_t i = 0; i < 16u; ++i)
  {
    if (keypad[i])
    {
      registers[Vx] = i;
      return;
    }
  }

  pc -= 2;
}

void Chip8::OP_Fx15()
{
  // Set delay timer = Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  delayTimer = registers[Vx];
}

void Chip8::OP_Fx18()
{
  // Set sound timer = Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  soundTimer = registers[Vx];
}

void Chip8::OP_Fx1E()
{
  // Set I = I + Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  index += registers[Vx];
}

void Chip8::OP_Fx29()
{
  // Set I = location of sprite for digit Vx
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t digit = registers[Vx];

  index = FONTSET_START_ADDRESS + (5 * digit);
}

void Chip8::OP_Fx33()
{
  // Store BCD representation of Vx in memory locations I, I+1 and I+2
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t value = registers[Vx];

  // Ones-place
  memory[index + 2] = value % 10;
  value /= 10;

  // Tens-place
  memory[index + 1] = value % 10;
  value /= 10;

  // Hundreds-place
  memory[index] = value % 10;
}

void Chip8::OP_Fx55()
{
  // Store registers V0 through Vx in memory starting at location I
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  for (uint8_t i = 0; i <= Vx; ++i)
  {
    memory[index + i] = registers[i];
  }
  index += Vx + 1;
}

void Chip8::OP_Fx65()
{
  // Read registers V0 through Vx from memory starting at location I
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  for (uint8_t i = 0; i <= Vx; ++i)
  {
    registers[i] = memory[index + i];
  }
  index += Vx + 1;
}



