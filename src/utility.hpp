#pragma once

#include "types.hpp"

#include <initializer_list>
#include <string_view>
#include <tuple>
#include <span>
#include <vector>

#include <glm/glm.hpp>

namespace bl {


  enum class shader_type {
    vertex, 
    fragment, 
    compute
  };

  u32 load_program(std::initializer_list<std::pair<shader_type, std::string_view>> sources);

  u32 load_texture_from_file(const std::string_view path);
  u32 load_texture_from_memory(const void* data, const usize size);


  std::string read_text_file(const std::string_view path);
  std::vector<u8> read_file(const std::string_view path);
  
  f32 random_noise(const glm::vec3 p);

  struct entropic_gradient_color {
    glm::vec4 color{};
    f32 delta{};
    f32 strength{ 1.0f };
    f32 entropy{ 0.0f };
    bool deleted{false};
  };

  constexpr bool operator<(const entropic_gradient_color& a, const entropic_gradient_color& b) {
    return a.delta < b.delta;
  }

  template<typename T> requires requires(T t) { t * T{1.0f}; t + t; }
  T fade(const T& t) { return t * t * t * (t * (t * T(6) - T(15)) + T(10)); }

  using entropic_gradient = std::vector<entropic_gradient_color>;

  glm::vec4 pick_gradient_color(entropic_gradient& grad, const f32 t);


}