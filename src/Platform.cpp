#include "Platform.h"
#include "shader.h"
#include <GLFW/glfw3.h>
#include <cstdint>
#include <gl/gl.h>
#include <iostream>
#include <array>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
  glViewport(0, 0, width, height); 
}

Platform::Platform(char const* title, int windowWidth, int windowHeight, int textureWidth, int textureHeight)
{
  this->textureWidth = textureWidth;
  this->textureHeight = textureHeight;
  
  // glfw
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

  // window
  window = glfwCreateWindow(windowWidth, windowHeight, title, NULL, NULL);
  if (window == NULL)
  {
    std::cout << "Failed to create window" << std::endl;
    glfwTerminate();
    return;
  }
  glfwMakeContextCurrent(window);
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

  // glad : load all OpenGL function pointers
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
  {
    std::cout << "Failed to initialize GLAD" << std::endl;
    return;
  }

  // build and compile shader
  shader = std::make_unique<Shader>("common/shader/shader.vs", "common/shader/shader.fs");

  // set up vertex data and configure attributes
  float vertices[] = {
    //positions                   // texture coords
    1.0f, 1.0f, 0.0f, 1.0f, 0.0f, // top right
    1.0f, -1.0f, 0.0f, 1.0f, 1.0f, // bottom right
    -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, //bottom left
    -1.0f, 1.0f, 0.0f, 0.0f, 0.0f // top left
  };
  unsigned int indices[] = {
    0, 1, 3,
    1, 2, 3
  };
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);

  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  // position attribute
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
  glEnableVertexAttribArray(0);

  // texture attribute
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  
  // load and create texture
  glGenTextures(1, &textureID);
  glBindTexture(GL_TEXTURE_2D, textureID);
  // set texture wrapping parameters
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  // set texture filtering parameters
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

  // generate texture image
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, textureWidth, textureHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  shader->use();
  shader->setInt("screenTexture", 0);

  // initialize Dear ImGui context & GLFW/OpenGL3 backends
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::StyleColorsDark();
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330");
}

Platform::~Platform()
{
  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);
  glDeleteBuffers(1, &EBO);
  glDeleteTextures(1, &textureID);
  
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  if (shader)
  {
    glDeleteProgram(shader->ID);
  }

  if (window)
  {
    glfwDestroyWindow(window);
  }
  glfwTerminate();
}

void Platform::Update(void const* buffer, int pitch, const std::function<void()>& drawUI)
{
  // activate and bind texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, textureID);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, pitch / sizeof(uint32_t));
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, textureWidth, textureHeight, GL_RGBA, GL_UNSIGNED_BYTE, buffer);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

  shader->use();
  glBindVertexArray(VAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  
  // render Dear ImGui overlay on top
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  if (drawUI)
  {
    drawUI();
  }

  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

  glfwSwapBuffers(window);
}

bool Platform::ProcessInput(uint8_t* keys, bool& reset)
{
  glfwPollEvents();
  if(glfwWindowShouldClose(window) || glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
  {
    glfwSetWindowShouldClose(window, true);
    return true;
  }

  // Edge trigger for reset so holding down doesn't continually reset
  static bool resetWasPressed = false;
  bool resetIsPressed = (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS);
  reset = (resetIsPressed && !resetWasPressed);
  resetWasPressed = resetIsPressed;

  constexpr std::array<int, 16> keyMap{
    GLFW_KEY_X, //0x0
    GLFW_KEY_1, //0x1
    GLFW_KEY_2, //0x2
    GLFW_KEY_3, //0x3
    GLFW_KEY_Q, //0x4
    GLFW_KEY_W, //0x5
    GLFW_KEY_E, //0x6
    GLFW_KEY_A, //0x7
    GLFW_KEY_S, //0x8
    GLFW_KEY_D, //0x9
    GLFW_KEY_Z, //0xA
    GLFW_KEY_C, //0xB
    GLFW_KEY_4, //0xC
    GLFW_KEY_R, //0xD
    GLFW_KEY_F, //0xE
    GLFW_KEY_V //0xF
  };

  for (int i = 0; i < 16; i++)
  {
    keys[i] = (glfwGetKey(window, keyMap[i]) == GLFW_PRESS) ? 1 : 0;
  }

  return false;
}
