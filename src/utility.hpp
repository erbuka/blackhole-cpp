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
  
  float random_noise(const glm::vec3 p);

  struct gradient_color {
    glm::vec3 color{};
    f32 delta{};
    f32 strength{ 1.0f };
    bool deleted{ false };
  };

  constexpr bool operator<(const gradient_color& a, const gradient_color& b) {
    return a.delta < b.delta;
  }

  using gradient = std::vector<gradient_color>;

  glm::vec3 pick_gradient_color(gradient& grad, const f32 t);




}