#include "app.hpp"

#include <array>
#include <string_view>
#include <iostream>
#include <format>
#include <chrono>

#include <glm/glm.hpp>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "utility.hpp"
#include "shader_program.hpp"
#include "res.generated.hpp"

namespace bl {


  struct frame {
    float elapsed_time;
    float delta_time;
  };

  static void resize();
  static void initialize();
  static void main_loop(const frame& frm);
  static void gl_debug_proc(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam);

  
  static glm::ivec2 get_window_size();


  static struct {
    GLFWwindow* window{ nullptr };

    u32 tx_render{};
    u32 prg_blit{};

    u32 va_blit;

  } s_app_data;

  static glm::ivec2 get_window_size() {
    glm::ivec2 ws;
    glfwGetWindowSize(s_app_data.window, &ws.x, &ws.y);
    return ws;
  }



  static void gl_debug_proc(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam) {
    const auto ts = std::chrono::hh_mm_ss(std::chrono::high_resolution_clock::now().time_since_epoch());
    std::cout << std::format("{1} {0}\n",
      std::string_view(message, length),
      ts);
  }

  static void resize() {
    const auto ws = get_window_size();

    glDeleteTextures(1, &s_app_data.tx_render);

    glCreateTextures(GL_TEXTURE_2D, 1, &s_app_data.tx_render);
    glTextureStorage2D(s_app_data.tx_render, 1, GL_RGBA32F, ws.x, ws.y);

    glTextureParameteri(s_app_data.tx_render, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(s_app_data.tx_render, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Temp
    //glTextureSubImage2D(s_app_data.tx_render, 0, 0, 0, ws.x, ws.y, GL_RED, GL_UNSIGNED_BYTE, std::vector<u8>(ws.x * ws.y, 255).data());

  }

  static void initialize() {
#ifdef _DEBUG
    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    glDebugMessageCallback(gl_debug_proc, nullptr);
#endif // _DEBUG

    // Initialize Blit vertex array
    {
      static constexpr std::array<glm::vec2, 6> s_vertices = {
        glm::vec2{ 0.0f, 0.0f },
        glm::vec2{ 1.0f, 0.0f },
        glm::vec2{ 1.0f, 1.0f },

        glm::vec2{ 0.0f, 0.0f },
        glm::vec2{ 1.0f, 1.0f },
        glm::vec2{ 0.0f, 1.0f },
      };

      u32 vb_blit;

      glCreateBuffers(1, &vb_blit);
      glBindBuffer(GL_ARRAY_BUFFER, vb_blit);
      glNamedBufferData(vb_blit, sizeof(glm::vec2) * s_vertices.size(), s_vertices.data(), GL_STATIC_DRAW);

      glCreateVertexArrays(1, &s_app_data.va_blit);
      glVertexArrayVertexBuffer(s_app_data.va_blit, 0, vb_blit, 0, sizeof(glm::vec2));

      glEnableVertexArrayAttrib(s_app_data.va_blit, 0);

      glVertexArrayAttribBinding(s_app_data.va_blit, 0, 0);
      glVertexArrayAttribFormat(s_app_data.va_blit, 0, 2, GL_FLOAT, GL_FALSE, 0);
    }

    // Load programs

    std::string_view v{ reinterpret_cast<const char*>(bl::res::blit_vs.data()), 10 };
    s_app_data.prg_blit = load_program({
      { shader_type::vertex, to_string_view(std::span(bl::res::blit_vs)) },
      { shader_type::fragment, to_string_view(std::span(bl::res::blit_fs) )}
    });


    resize();

  }

  static void main_loop(const frame& frm) {


    const auto ws = get_window_size();

    // Blit texture to front buffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glViewport(0, 0, ws.x, ws.y);
    
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glBindTextureUnit(0, s_app_data.tx_render);

    glUseProgram(s_app_data.prg_blit);
    glProgramUniform1i(s_app_data.prg_blit, glGetUniformLocation(s_app_data.prg_blit, "uTexture"), 0);

    glBindVertexArray(s_app_data.va_blit);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glFlush();

  }


  i32 start() {

    using clock_t = std::chrono::high_resolution_clock;

    /* Initialize the library */
    if (!glfwInit())
      return -1;

    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);

#ifdef _DEBUG
    glfwWindowHint(GLFW_CONTEXT_DEBUG, GLFW_TRUE);
#endif // _DEBUG


    /* Create a windowed mode window and its OpenGL context */
    s_app_data.window = glfwCreateWindow(1280, 800, "Hello World", NULL, NULL);
    if (!s_app_data.window)
    {
      glfwTerminate();
      return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(s_app_data.window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    initialize();

    const auto start_time = clock_t::now();
    auto curr_time = clock_t::now();
    auto prev_time = clock_t::now();

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(s_app_data.window))
    {
      curr_time = clock_t::now();
      const std::chrono::duration<float> delta = curr_time - prev_time;
      const std::chrono::duration<float> elapsed = curr_time - start_time;
      prev_time = curr_time;

      main_loop({
        .elapsed_time = elapsed.count(),
        .delta_time = delta.count()
      });

      /* Swap front and back buffers */
      glfwSwapBuffers(s_app_data.window);

      /* Poll for and process events */
      glfwPollEvents();
    }

    glfwTerminate();
    return 0;
  }

}
