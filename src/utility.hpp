#pragma once

#include "types.hpp"

#include <string_view>
#include <span>

namespace bl {

  template<typename CharT, usize Extent>
  std::string_view to_string_view(const std::span<CharT, Extent> data) {
    return std::string_view{ reinterpret_cast<const char*>(data.data()), data.size() };
  }

}