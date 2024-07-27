#include "shader_program.hpp"

#include <vector>
#include <array>
#include <stdexcept>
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

}