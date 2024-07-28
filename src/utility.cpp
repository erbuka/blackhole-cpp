#include "utility.hpp"

#include <format>
#include <array>
#include <vector>
#include <fstream>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glad/glad.h>

namespace bl {
  static constexpr auto get_gl_shader_type(const shader_type type) {
    switch (type)
    {
    case shader_type::fragment: return GL_FRAGMENT_SHADER;
    case shader_type::vertex: return GL_VERTEX_SHADER;
    case shader_type::compute: return GL_COMPUTE_SHADER;
    default: return 0;
    }
  }

  u32 load_texture_from_file(const std::string_view path) {
    const auto data = read_file(path);
    return load_texture_from_memory(data.data(), data.size());
  }


  u32 load_texture_from_memory(const void* data, const usize size) {
    
    i32 x, y, channels;

    stbi_set_flip_vertically_on_load(true);
    float* img_data = stbi_loadf_from_memory(static_cast<const u8*>(data), size, &x, &y, &channels, 4);
    
    u32 tex;

    glCreateTextures(GL_TEXTURE_2D, 1, &tex);
    glTextureStorage2D(tex, 1, GL_RGBA32F, x, y);
    
    glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTextureSubImage2D(tex, 0, 0, 0, x, y, GL_RGBA, GL_FLOAT, img_data);
    
    stbi_image_free(img_data);

    return tex;

  }

  u32 load_shader(const shader_type type, const std::string_view src) {
    const u32 shader = glCreateShader(get_gl_shader_type(type));

    glShaderSource(shader, 1, std::array{ src.data() }.data(), std::array{ static_cast<i32>(src.size()) }.data());
    glCompileShader(shader);

    i32 compile_status;

    glGetShaderiv(shader, GL_COMPILE_STATUS, &compile_status);

    if (compile_status == GL_FALSE) {
      i32 log_len;
      std::string info_log;

      glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);

      info_log.resize(log_len, 0);


      glGetShaderInfoLog(shader, log_len, nullptr, info_log.data());
      glDeleteShader(shader);

      return 0;
    }

    return shader;


  }

  u32 load_program(std::initializer_list<std::pair<shader_type, std::string_view>> sources) {

    const u32 prg = glCreateProgram();

    std::vector<u32> shaders;
    shaders.reserve(sources.size());

    for (const auto [type, src] : sources) {
      const auto s = load_shader(type, src);
      glAttachShader(prg, s);
      shaders.push_back(s);
    }


    glLinkProgram(prg);

    i32 link_status;
    glGetProgramiv(prg, GL_LINK_STATUS, &link_status);

    if (link_status == GL_FALSE) {
      i32 log_len;
      std::string info_log;

      glGetProgramiv(prg, GL_INFO_LOG_LENGTH, &log_len);

      info_log.resize(log_len, 0);

      glGetProgramInfoLog(prg, log_len, nullptr, info_log.data());

      for (const auto s : shaders)
        glDeleteShader(s);

      glDeleteProgram(prg);
      return 0;

    }

    for (const auto s : shaders)
      glDetachShader(prg, s);


    return prg;


  }

  std::vector<u8> read_file(const std::string_view path) {

    std::ifstream is(path.data(), std::ios_base::binary);

    if (!is.good()) {
      throw std::runtime_error(std::format("Can't open file: {}", path));
    }

    is.seekg(0, std::ios_base::end);
    const auto length = is.tellg();
    std::vector<u8> data;
    data.resize(length);
    
    is.seekg(0, std::ios_base::beg);
    is.read(reinterpret_cast<char*>(data.data()), data.size());

    is.close();

    return data;

  }

  std::string read_text_file(const std::string_view path) {
    const auto data = read_file(path);
    return std::string(reinterpret_cast<const char*>(data.data()), data.size());

  }


}