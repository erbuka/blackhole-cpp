#include "app.hpp"

#include <array>
#include <string_view>
#include <iostream>
#include <format>
#include <chrono>
#include <algorithm>
#include <ranges>
#include <execution>
#include <future>
#include <fstream>
#include <filesystem>
#include <map>

#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <glm/gtc/noise.hpp>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <json/json.hpp>

#include "config.hpp"
#include "bloom.hpp"
#include "camera.hpp"
#include "utility.hpp"

namespace bl {

  struct frame {
    f32 elapsed_time;
    f32 delta_time;
  };

  static constexpr std::string_view s_configs_file = "res/config.cfg";
  static constexpr std::string_view s_json_configs_file = "res/config.json";
  static constexpr u32 s_bh_disk_tex_definition = 64;

  static glm::vec2 get_mouse_pos();
  static glm::ivec2 get_window_size();
  static void resize();
  static void initialize();
  static void load_configs();
  static void save_configs();
  static void main_loop(const frame& frm);
  static std::vector<glm::vec4> generate_accretion_disk_texture_data(const glm::u64vec3 size);
  static void regenerate_accretion_disk_texture();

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
    glm::vec2 prev_mouse_pos{};

    std::future<std::vector<glm::vec4>> accretion_disk_texture_data;

    std::map<std::string, config> configs;
    std::string selected_config_name;
    std::array<char, 50> new_config_name{ 0 };

    bool rendering_enabled{ true };
    bool bloom_enabled{ true };

  } s_app_data;

  static config s_config;


  static void glfw_mouse_button_cb(GLFWwindow* window, int button, int action, [[maybe_unused]] int mods) {

    // ImGui wants to capture the input, so don't dispatch to the game ui
    if (ImGui::GetIO().WantCaptureMouse)
      return;

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
      if (action == GLFW_PRESS) {
        s_app_data.camera_control_active = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        s_app_data.prev_mouse_pos = get_mouse_pos();
      }
      else {
        s_app_data.camera_control_active = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
      }
    }
  }


  static void glfw_cursor_pos_cb([[maybe_unused]] GLFWwindow* window, double xpos, double ypos) {
    if (!s_app_data.camera_control_active)
      return;

    const glm::vec2 ws = get_window_size();

    const glm::vec2 current_pos{ xpos, ypos };
    const auto delta_pos = (current_pos - s_app_data.prev_mouse_pos) / ws * s_app_data.camera_sensitivity;
    s_app_data.prev_mouse_pos = current_pos;

    auto& cam = s_app_data.cam;
    cam.rotate_x(delta_pos.x);
    cam.rotate_y(-delta_pos.y);
    cam.update();

  }

  static void glfw_window_size_cb([[maybe_unused]] GLFWwindow* window, [[maybe_unused]] int width, [[maybe_unused]] int height) {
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



  static void gl_debug_proc([[maybe_unused]] GLenum source,
    [[maybe_unused]] GLenum type,
    [[maybe_unused]] GLuint id,
    [[maybe_unused]] GLenum severity,
    GLsizei length,
    const GLchar* message,
    [[maybe_unused]] const void* userParam) {
    const auto ts = std::chrono::hh_mm_ss(std::chrono::high_resolution_clock::now().time_since_epoch());
    std::cout << std::format("{1} {0}\n",
      std::string_view(message, length),
      ts);
  }

  static void save_configs() {
    std::ofstream out;
    out.open(std::filesystem::path(s_json_configs_file));
    out << json::value(s_app_data.configs).dump();
    out.close();
  }

  static void load_configs() {
    std::filesystem::path file_path(s_json_configs_file);

    if(std::filesystem::exists(file_path)) {
      json::parse(read_text_file(file_path.string())).into(s_app_data.configs);
    }
  }

  static void resize() {
    const auto ws = get_window_size();

    glDeleteTextures(1, &s_app_data.tx_render);

    glCreateTextures(GL_TEXTURE_2D, 1, &s_app_data.tx_render);
    glTextureStorage2D(s_app_data.tx_render, 1, GL_RGBA32F, ws.x, ws.y);

    glTextureParameteri(s_app_data.tx_render, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(s_app_data.tx_render, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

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
      { shader_type::compute, read_text_file("res/shaders/blackhole.comp")}
      });

    // Textures
    {
      s_app_data.tx_background = load_texture_from_file("res/bg2.hdr");
    }


    // Accretion disk
    regenerate_accretion_disk_texture();

    {
      IMGUI_CHECKVERSION();
      ImGui::CreateContext();
      ImGui_ImplGlfw_InitForOpenGL(s_app_data.window, true);
      ImGui_ImplOpenGL3_Init("#version 130");
    }

    load_configs();

    resize();

  }

  // This can take quite sometime to process, so it's better to make it asynchronous
  // We'll collect the result (future) in the mainloop when available and replace the texture
  static void regenerate_accretion_disk_texture() {
    s_app_data.accretion_disk_texture_data = std::async(std::launch::async, [] {
      return generate_accretion_disk_texture_data({ s_config.blackhole_disk_noise_volume_width, s_bh_disk_tex_definition, s_bh_disk_tex_definition });
      });
  }

  // Had to implement my own perlin noise because I coundn't really control repetition of glm::perlin
  static std::vector<glm::vec4> generate_accretion_disk_texture_data(const glm::u64vec3 size) {

    std::vector<glm::vec4> data;
    data.resize(size.x * size.y * size.z);

    const auto z_range = std::views::iota(usize{ 0 }, size.z);

    // The noise will repeat on the x axis, so we'll use that to calculate the pitch/frequency
    const f32 divider = static_cast<f32>(size.x);

    std::for_each(std::execution::par_unseq, z_range.begin(), z_range.end(), [&](const auto z) {
      for (const auto y : std::views::iota(usize{ 0 }, size.y)) {
        for (const auto x : std::views::iota(usize{ 0 }, size.x)) {
          const auto idx = z * size.y * size.x + y * size.x + x;
          const glm::vec3 v = { x , y , z };

          static constexpr u32 octaves = 8;
          static constexpr f32 persistance = 1.0f;
          f32 mag{ 1.0f }, max{ 0.0f }, val{ 0.0f };

          for (const auto o : std::views::iota(u32{ 0 }, octaves)) {
            const auto frequency = 1 << o;
            const f32 pitch = divider / static_cast<f32>(frequency);
            const auto norm = v / divider;

            const auto p0 = (glm::floor(v / pitch) * pitch) / divider;
            const auto p1 = p0 + pitch / divider;

            const f32 n000 = random_noise({ p0.x, p0.y, p0.z });
            const f32 n001 = random_noise({ p1.x, p0.y, p0.z });
            const f32 n010 = random_noise({ p0.x, p1.y, p0.z });
            const f32 n011 = random_noise({ p1.x, p1.y, p0.z });
            const f32 n100 = random_noise({ p0.x, p0.y, p1.z });
            const f32 n101 = random_noise({ p1.x, p0.y, p1.z });
            const f32 n110 = random_noise({ p0.x, p1.y, p1.z });
            const f32 n111 = random_noise({ p1.x, p1.y, p1.z });

            const auto t = fade((norm - p0) / (p1 - p0));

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

          // Apply a configurable smoothstep to the noise 
          const auto nval = glm::smoothstep(s_config.blackhole_disk_noise_easing.x, s_config.blackhole_disk_noise_easing.y, val / max);

          // Compute two factors on the z and y axis (between 0 and 1)
          const f32 tz = v.z / static_cast<f32>(size.z);
          const f32 ty = std::abs(v.y / static_cast<f32>(size.y) * 2.0f - 1.0f);

          // The height of the disk should decrease as we move away from the center
          const float distance_falloff = fade((1.0f - tz) * (1.0f - ty));

          // Use the z factor to pick a color from the gradient
          // Use nval as the density value, multiplied by the distance falloff
          data[idx] = pick_gradient_color(s_config.blackhole_disk_gradient, tz) * glm::vec4({ 1.0f, 1.0f, 1.0f, nval * distance_falloff });

        }
      }
      });

    return data;

  }

  static void main_loop(const frame& frm) {

    const auto ws = get_window_size();


    // Reload accretion disk texture
    if (s_app_data.accretion_disk_texture_data.valid() &&
      s_app_data.accretion_disk_texture_data.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {

      auto data = s_app_data.accretion_disk_texture_data.get();

      auto& tex = s_app_data.tx_accretion_disk;

      glDeleteTextures(1, &tex);

      glCreateTextures(GL_TEXTURE_3D, 1, &tex);
      glTextureStorage3D(tex, 1, GL_RGBA16F, static_cast<u32>(s_config.blackhole_disk_noise_volume_width), s_bh_disk_tex_definition, s_bh_disk_tex_definition);
      glTextureSubImage3D(tex, 0, 0, 0, 0, static_cast<u32>(s_config.blackhole_disk_noise_volume_width), s_bh_disk_tex_definition, s_bh_disk_tex_definition, GL_RGBA, GL_FLOAT, data.data());

      glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

      glTextureParameteri(tex, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
      glTextureParameteri(tex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTextureParameteri(tex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    }


    // Run compute shader 
    if (s_app_data.rendering_enabled) {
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
      glUniform1f(glGetUniformLocation(prg, "uBHDiskRotationFactor"), s_config.blackhole_disk_rotation_factor);

      glUniform1f(glGetUniformLocation(prg, "uBackgroundMultiplier"), s_config.background_multiplier);

      glDispatchCompute(ws.x / 8, ws.y / 4, 1);

    }

    // Apply bloom


    const u32 tx_bloom = s_app_data.bloom_enabled ?
      s_app_data.fx_bloom.apply(s_app_data.tx_render, s_config.bloom_threshold, s_config.bloom_knee, s_config.bloom_strength) :
      s_app_data.tx_render;

    // Blit texture to front buffer
    {

      glEnable(GL_FRAMEBUFFER_SRGB);

      glViewport(0, 0, ws.x, ws.y);

      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

      glBindTextureUnit(0, s_app_data.tx_render);
      glBindTextureUnit(1, tx_bloom);


      glUseProgram(s_app_data.prg_blit);
      glUniform1i(glGetUniformLocation(s_app_data.prg_blit, "uTexture"), 0);
      glUniform1i(glGetUniformLocation(s_app_data.prg_blit, "uBloom"), 1);
      glUniform1f(glGetUniformLocation(s_app_data.prg_blit, "uExposure"), s_config.exposure);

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

      if (ImGui::CollapsingHeader("Rendering", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Rendering Enabled", &s_app_data.rendering_enabled);
        ImGui::Checkbox("Bloom Enabled", &s_app_data.bloom_enabled);
      }

      if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat("Tilt", &s_config.camera_tilt, 0.01f, -45.0f, 45.0f);
        s_app_data.cam.tilt(glm::radians(s_config.camera_tilt));
        s_app_data.cam.update();
      }

      if (ImGui::CollapsingHeader("Configuration", ImGuiTreeNodeFlags_DefaultOpen)) {

        ImGui::SetNextItemWidth(150);
        if (ImGui::BeginCombo("Current Config", s_app_data.selected_config_name.c_str())) {

          for (const auto& [name, cfg] : s_app_data.configs) {
            if (ImGui::Selectable(name.c_str(), name == s_app_data.selected_config_name)) {
              s_app_data.selected_config_name = name;
            }
          }

          ImGui::EndCombo();
        }

        ImGui::SameLine();
        if (ImGui::Button("Load") && s_app_data.configs.contains(s_app_data.selected_config_name)) {
          s_config = s_app_data.configs[s_app_data.selected_config_name];
          regenerate_accretion_disk_texture();
        }

        ImGui::SameLine();
        if (ImGui::Button("Save") && s_app_data.configs.contains(s_app_data.selected_config_name)) {
          s_app_data.configs[s_app_data.selected_config_name] = s_config;
          save_configs();
        }

        ImGui::SameLine();
        if (ImGui::Button("Delete")) {
          s_app_data.configs.erase(s_app_data.selected_config_name);
          s_app_data.selected_config_name.clear();
          save_configs();
        }

        ImGui::SetNextItemWidth(150);
        ImGui::InputText("Name", s_app_data.new_config_name.data(), s_app_data.new_config_name.size());

        ImGui::SameLine();
        if (ImGui::Button("New") && std::strlen(s_app_data.new_config_name.data())) {
          const std::string name = s_app_data.new_config_name.data();
          s_app_data.configs[name] = {};
          s_app_data.selected_config_name = name;
          save_configs();
          s_app_data.new_config_name = { 0 };
        }

      }

      if (ImGui::CollapsingHeader("Black hole", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat("Radius", &s_config.blackhole_radius);
      }


      if (ImGui::CollapsingHeader("Accretion Disk", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat("Distance Factor", &s_config.blackhole_disk_distance_factor, 0.01f);
        ImGui::DragFloat("Width", &s_config.blackhole_disk_width);
        ImGui::DragFloat("Height", &s_config.blackhole_disk_height);
        ImGui::DragFloat("Lightness", &s_config.blackhole_disk_lightness, 0.01f);
        ImGui::DragFloat("RotationFactor", &s_config.blackhole_disk_rotation_factor, 0.001f);
      }

      if (ImGui::CollapsingHeader("Accretion Disk Volume", ImGuiTreeNodeFlags_DefaultOpen)) {

        static const u64 s_bh_tex_disk_max_width = s_bh_disk_tex_definition * 8;

        ImGui::DragScalar("Volume Width", ImGuiDataType_U64,
          &s_config.blackhole_disk_noise_volume_width,
          1,
          &s_bh_disk_tex_definition,
          &s_bh_tex_disk_max_width,
          0,
          ImGuiSliderFlags_AlwaysClamp);


        ImGui::DragFloatRange2("Noise Easing (Smoothstep)",
          &s_config.blackhole_disk_noise_easing.x,
          &s_config.blackhole_disk_noise_easing.y,
          0.01f, 0.0f, 1.0f);

        u32 i = 0;
        bool color_deleted = false;

        for (auto& grad_color : s_config.blackhole_disk_gradient) {

          ImGui::PushID(i++);

          ImGui::SetNextItemWidth(200);
          ImGui::ColorEdit4("", glm::value_ptr(grad_color.color), ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_Float);

          ImGui::SameLine();
          ImGui::SetNextItemWidth(100);
          ImGui::DragFloat("STR", &grad_color.strength, 0.001f, 0.0f, 100.0f);

          ImGui::SameLine();
          ImGui::SetNextItemWidth(100);
          ImGui::DragFloat("ENT", &grad_color.entropy, 0.001f, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);

          ImGui::SameLine();
          ImGui::SetNextItemWidth(100);
          ImGui::DragFloat("DLT", &grad_color.delta, 0.001f, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);

          ImGui::SameLine();
          ImGui::SetNextItemWidth(100);
          if (ImGui::Button("- Remove")) {
            grad_color.deleted = true;
            color_deleted = true;
          }

          ImGui::PopID();

        }

        if (color_deleted) {
          const auto removed = std::ranges::remove_if(s_config.blackhole_disk_gradient, [](const auto& c) { return c.deleted; });
          s_config.blackhole_disk_gradient.erase(removed.begin(), removed.end());
        }

        ImGui::SetNextItemWidth(100);
        if (ImGui::Button("+ Add Color")) {
          s_config.blackhole_disk_gradient.push_back({});
        }

        ImGui::SameLine();
        const bool is_generating = s_app_data.accretion_disk_texture_data.valid();
        ImGui::BeginDisabled(is_generating);
        if (ImGui::Button(is_generating ? "Generating..." : "Regenerate Volume")) {
          regenerate_accretion_disk_texture();
        }
        ImGui::EndDisabled();
      }

      if (ImGui::CollapsingHeader("Postprocessing", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat("Background Multiplier", &s_config.background_multiplier, 0.01f);
        ImGui::DragFloat("Bloom Threshold", &s_config.bloom_threshold, 0.01f);
        ImGui::DragFloat("Bloom Knee", &s_config.bloom_knee, 0.01f);
        ImGui::DragFloat("Bloom Strength", &s_config.bloom_strength, 0.01f);
        ImGui::DragFloat("Exposure", &s_config.exposure, 0.01f);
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
    s_app_data.window = glfwCreateWindow(1280, 800, "Hello World", nullptr, nullptr);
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
      const std::chrono::duration<f32> delta = curr_time - prev_time;
      const std::chrono::duration<f32> elapsed = curr_time - start_time;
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
