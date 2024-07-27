#pragma once

#include <initializer_list>
#include <string_view>
#include <tuple>

#include "types.hpp"

namespace bl {

  enum class shader_type {
    vertex, 
    fragment, 
    compute
  };

  u32 load_program(std::initializer_list<std::pair<shader_type, std::string_view>> sources);


}