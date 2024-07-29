#include "app.hpp"

#include <array>
#include <string_view>
#include <iostream>
#include <format>
#include <chrono>
#include <algorithm>
#include <ranges>
#include <execution>

#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <glm/gtc/noise.hpp>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>


#include "bloom.hpp";
#include "camera.hpp"
#include "utility.hpp"


namespace bl {

  struct frame {
    float elapsed_time;
    float delta_time;
  };

  static glm::vec2 get_mouse_pos();
  static glm::ivec2 get_window_size();
  static void resize();
  static void initialize();
  static void main_loop(const frame& frm);
  
  static void gl_debug_proc(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam);
  static void glfw_window_size_cb(GLFWwindow* window, int width, int height);
  static void glfw_cursor_pos_cb(GLFWwindow* window, double xpos, double ypos);
  static void glfw_mouse_button_cb(GLFWwindow* window, int button, int action, int mods);


  static struct {
    GLFWwindow* window{ nullptr };

    u32 tx_render{}, tx_background{}, tx_accretion_disk{};

    u32 prg_blit{}, prg_blackhole{};

    u32 va_blit{};

    camera cam;

    bloom fx_bloom;

    f32 camera_sensitivity{ 1.0f };

    bool camera_control_active{ false };
    glm::vec2 prev_mouse_pos;

  } s_app_data;

  static struct {

    f32 blackhole_radius{ 30.0f };
    f32 blackhole_disk_distance_factor{ 3.0f };
    f32 blackhole_disk_width{ 150.0f };
    f32 blackhole_disk_height{ 5.0f };
    f32 blackhole_disk_lightness{ 0.2f };

    f32 bloom_threshold{ 1.0f };
    f32 bloom_knee{ 0.2f };
    f32 bloom_strength{ 1.0f };

  } s_config;


  static void glfw_mouse_button_cb(GLFWwindow* window, int button, int action, int mods) {

    // ImGui wants to capture the input, so don't dispatch to the game ui
    if (ImGui::GetIO().WantCaptureMouse)
      return;

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
      if (action == GLFW_PRESS) {
        s_app_data.camera_control_active = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        s_app_data.prev_mouse_pos = get_mouse_pos();
      } else {
        s_app_data.camera_control_active = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
      }
    }
  }


  static void glfw_cursor_pos_cb(GLFWwindow* window, double xpos, double ypos) {
    if (!s_app_data.camera_control_active)
      return;


    const glm::vec2 ws = get_window_size();

    const auto current_pos = get_mouse_pos();
    const auto delta_pos = (current_pos - s_app_data.prev_mouse_pos) / ws * s_app_data.camera_sensitivity;
    s_app_data.prev_mouse_pos = current_pos;

    auto& cam = s_app_data.cam;
    cam.rotate_x(delta_pos.x);
    cam.rotate_y(-delta_pos.y);
    cam.update();

  }

  static void glfw_window_size_cb(GLFWwindow* window, int width, int height) {
    resize();
  }

  static glm::vec2 get_mouse_pos() {
    double x, y;
    glfwGetCursorPos(s_app_data.window, &x, &y);
    return { x, y };
  }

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

    s_app_data.prg_blit = load_program({
      { shader_type::vertex, read_text_file("res/shaders/blit.vs")},
      { shader_type::fragment, read_text_file("res/shaders/blit.fs")}
    });

    s_app_data.prg_blackhole = load_program({
      { shader_type::compute, read_text_file("res/shaders/blackhole.comp" )}
    });

    // Textures
    {
      s_app_data.tx_background = load_texture_from_file("res/bg1.hdr");
    }


    // Accretion disk
    {
      static constexpr usize s_size = 256;
      std::vector<float> data;
      data.resize(s_size * s_size * s_size);

      const auto z_range = std::views::iota(usize{ 0 }, s_size);


      std::for_each(std::execution::par_unseq, z_range.begin(), z_range.end(), [&data](const auto z) {
        for (const auto y : std::views::iota(usize{ 0 }, s_size))
          for (const auto x : std::views::iota(usize{ 0 }, s_size)) {
            const auto idx = z * s_size * s_size + y * s_size + x;
            const glm::vec3 v = { x  , y  , z };
            

            /*
            static constexpr u32 octaves = 8;
            static constexpr f32 persistance = 0.65f;
            f32 mag{ 1.0f }, max{ 0.0f }, val{ 0.0f };
            for (const auto o : std::views::iota(u32{0}, octaves)) {
              const auto frequency = 1 << o;
              val += mag * (glm::perlin(glm::vec3{ x, y, z } / glm::vec3{ static_cast<f32>(frequency) }, glm::vec3{ s_size }) * 0.5 + 0.5);
              max += mag;
              mag *= persistance;
            }
            // Applying smoothstep to "remove" some matter and so have
            data[idx] = glm::smoothstep(0.45f, 0.75f, val / max);
            */

            /*
            * Had to implement my own perlin noise because I coundn't really control repetition of glm::perlin
            */
            static constexpr u32 octaves = 8;
            static constexpr f32 persistance = 0.75f;
            f32 mag{ 1.0f }, max{ 0.0f }, val{ 0.0f };

            for (const auto o : std::views::iota(u32{ 0 }, octaves)) {
              const auto frequency = 1 << o;
              const f32 pitch = s_size / static_cast<f32>(frequency);
              //const auto p = glm::vec3{ x, y, z };
              const auto norm = v / static_cast<f32>(s_size);

              const auto p0 = (glm::floor(v / pitch) * pitch) / static_cast<f32>(s_size);
              const auto p1 = p0 + pitch / static_cast<f32>(s_size);

              const f32 n000 = random_noise({ p0.x, p0.y, p0.z });
              const f32 n001 = random_noise({ p1.x, p0.y, p0.z });
              const f32 n010 = random_noise({ p0.x, p1.y, p0.z });
              const f32 n011 = random_noise({ p1.x, p1.y, p0.z });
              const f32 n100 = random_noise({ p0.x, p0.y, p1.z });
              const f32 n101 = random_noise({ p1.x, p0.y, p1.z });
              const f32 n110 = random_noise({ p0.x, p1.y, p1.z });
              const f32 n111 = random_noise({ p1.x, p1.y, p1.z });

              const auto tl = (norm - p0) / (p1 - p0);
              const auto t = tl * tl * tl * (tl * (tl * 6.0f - 15.0f) + 10.0f);

              const auto f0x = glm::mix(n000, n001, t.x);
              const auto f1x = glm::mix(n010, n011, t.x);
              const auto f2x = glm::mix(n100, n101, t.x);
              const auto f3x = glm::mix(n110, n111, t.x);

              const auto f0y = glm::mix(f0x, f1x, t.y);
              const auto f1y = glm::mix(f2x, f3x, t.y);
              
              const auto f0z = glm::mix(f0y, f1y, t.z);

              val += mag * f0z;
              max += mag;
              mag *= persistance;
            }

            // Attenuate the final value based on the distance from the center

            glm::vec2 center_yz{ s_size / 2, s_size / 2 };
            glm::vec2 v_yz{ v.y, v.z };

            const f32 distance = glm::length(center_yz - v_yz);
            const f32 factor = glm::clamp(1.0f - distance * 2.0f / s_size, 0.0f, 1.0f); // This is linear
            const f32 attenuation = glm::smoothstep(0.0f, 0.025f, factor);

            // Applying smoothstep to "remove" some matter and so have
            //data[idx] = glm::smoothstep(0.35f, 0.75f, val * attenuation / max);
            data[idx] = glm::smoothstep(0.35f, 0.75f, val / max);

          }
      });



      auto& tex = s_app_data.tx_accretion_disk;
      glCreateTextures(GL_TEXTURE_3D, 1, &tex);
      glTextureStorage3D(tex, 1, GL_R16F, s_size, s_size, s_size);
      glTextureSubImage3D(tex, 0, 0, 0, 0, s_size, s_size, s_size, GL_RED, GL_FLOAT, data.data());

      glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    }

    {
      IMGUI_CHECKVERSION();
      ImGui::CreateContext();
      ImGui_ImplGlfw_InitForOpenGL(s_app_data.window, true);
      ImGui_ImplOpenGL3_Init("#version 130");
    }

    resize();


  }

  static void main_loop(const frame& frm) {

    const auto ws = get_window_size();

    // Handle input
    {
    }

    // Run compute shader 
    {
      const auto& cam = s_app_data.cam;
      const auto prg = s_app_data.prg_blackhole;

      glUseProgram(prg);

      glBindImageTexture(0, s_app_data.tx_render, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
      glBindTextureUnit(1, s_app_data.tx_background);
      glBindTextureUnit(2, s_app_data.tx_accretion_disk);

      glUniform1i(glGetUniformLocation(prg, "uOutImg"), 0);
      glUniform1i(glGetUniformLocation(prg, "uBackground"), 1);
      glUniform1i(glGetUniformLocation(prg, "uAccretionDisk"), 2);

      glUniform1f(glGetUniformLocation(prg, "uTime"), frm.elapsed_time);

      glUniform3fv(glGetUniformLocation(prg, "uCameraPosition"), 1, glm::value_ptr(cam.position()));
      glUniform3fv(glGetUniformLocation(prg, "uCameraForward"), 1, glm::value_ptr(cam.forward()));
      glUniform3fv(glGetUniformLocation(prg, "uCameraUp"), 1, glm::value_ptr(cam.up()));
      glUniform3fv(glGetUniformLocation(prg, "uCameraRight"), 1, glm::value_ptr(cam.right()));
      glUniform1f(glGetUniformLocation(prg, "uCameraFovY"), glm::radians(45.0f));

      glUniform1f(glGetUniformLocation(prg, "uBHRadius"), s_config.blackhole_radius);
      glUniform1f(glGetUniformLocation(prg, "uBHDiskDistanceFactor"), s_config.blackhole_disk_distance_factor);
      glUniform1f(glGetUniformLocation(prg, "uBHDiskWidth"), s_config.blackhole_disk_width);
      glUniform1f(glGetUniformLocation(prg, "uBHDiskHeight"), s_config.blackhole_disk_height);
      glUniform1f(glGetUniformLocation(prg, "uBHDiskLightness"), s_config.blackhole_disk_lightness);


      glDispatchCompute(ws.x / 8, ws.y / 4, 1);

    }

    // Apply bloom
    const u32 tx_bloom = s_app_data.fx_bloom.apply(s_app_data.tx_render, s_config.bloom_threshold, s_config.bloom_knee, s_config.bloom_strength);

    // Blit texture to front buffer
    {

      glEnable(GL_FRAMEBUFFER_SRGB);

      glViewport(0, 0, ws.x, ws.y);

      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

      glBindTextureUnit(0, s_app_data.tx_render);
      glBindTextureUnit(1, tx_bloom);


      glUseProgram(s_app_data.prg_blit);
      glProgramUniform1i(s_app_data.prg_blit, glGetUniformLocation(s_app_data.prg_blit, "uTexture"), 0);
      glProgramUniform1i(s_app_data.prg_blit, glGetUniformLocation(s_app_data.prg_blit, "uBloom"), 1);

      glBindVertexArray(s_app_data.va_blit);
      glDrawArrays(GL_TRIANGLES, 0, 6);

      glFlush();

      glDisable(GL_FRAMEBUFFER_SRGB);

    }

    // ImGui 
    {
      ImGui_ImplOpenGL3_NewFrame();
      ImGui_ImplGlfw_NewFrame();
      ImGui::NewFrame();

      //ImGui::SetNextWindowPos({ 0, 0 });
      ImGui::Begin("Config");

      if (ImGui::CollapsingHeader("Black hole", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat("Radius", &s_config.blackhole_radius);
      }

      if (ImGui::CollapsingHeader("Accretion Disk", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat("Distance Factor", &s_config.blackhole_disk_distance_factor, 0.01f);
        ImGui::DragFloat("Width", &s_config.blackhole_disk_width);
        ImGui::DragFloat("Height", &s_config.blackhole_disk_height);
        ImGui::DragFloat("Lightness", &s_config.blackhole_disk_lightness, 0.01f);      
      }

      if (ImGui::CollapsingHeader("Postprocessing", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat("Bloom Threshold", &s_config.bloom_threshold, 0.01f);
        ImGui::DragFloat("Bloom Knee", &s_config.bloom_knee, 0.01f);
        ImGui::DragFloat("Bloom Strength", &s_config.bloom_strength, 0.01f);
      }

      ImGui::End();

      ImGui::Render();
      ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    }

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

    glfwSetWindowSizeCallback(s_app_data.window, glfw_window_size_cb);
    glfwSetCursorPosCallback(s_app_data.window, glfw_cursor_pos_cb);
    glfwSetMouseButtonCallback(s_app_data.window, glfw_mouse_button_cb);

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
