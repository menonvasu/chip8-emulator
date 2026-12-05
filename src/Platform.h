#pragma once

#include <cstdint>
#include <functional>
#include <memory>

struct GLFWwindow;
class Shader;

class Platform {
public:
  Platform(char const* title, int windowWidth, int windowHeight, int textureWidth, int textureHeight);
  ~Platform();

  Platform(const Platform&) = delete;
  Platform& operator=(const Platform&) = delete;

  // render step
  void Update(void const* buffer, int pitch, const std::function<void()>& drawUI = nullptr);

  // input step
  bool ProcessInput(uint8_t* keys, bool& reset);

private:
  GLFWwindow* window{};

  int textureWidth{};
  int textureHeight{};

  unsigned int VAO{}, VBO{}, EBO{}, textureID {};

  std::unique_ptr<Shader> shader;
};

static void framebuffer_size_callback(GLFWwindow* window, int width, int height);


