#pragma once

#include "types.hpp"

#include <initializer_list>
#include <string_view>
#include <tuple>
#include <span>
#include <vector>
#include <fstream>
#include <ranges>

#include <glm/glm.hpp>

namespace bl {


  enum class shader_type {
    vertex,
    fragment,
    compute
  };

  template <typename T, usize N>
  class static_vector {
  public:

    using storage_t = std::array<T, N>;
    using iterator_t = std::ranges::iterator_t<storage_t>;

    constexpr static_vector() = default;
    constexpr static_vector(const std::initializer_list<T> init) : _size(init.size()) {
      std::ranges::copy(init, _data.begin());
    }

    constexpr auto begin() { return _data.begin(); }
    constexpr auto end() { return _data.begin() + _size; }

    constexpr auto begin() const { return _data.begin(); }
    constexpr auto end() const { return _data.begin() + _size; }

    constexpr void push_back(const T& t) { _data[_size++] = t; }

    constexpr void erase(iterator_t first, iterator_t last) {
      const auto diff = last - first;

      for (auto it0 = first, it1 = first + diff; it0 != end() && it1 != end(); ++it0, ++it1) {
        *it0 = std::move(*it1);
      }

      _size -= diff;

    }


    T& operator[](const usize i) { return _data[i]; }
    const T& operator[](const usize i) const { return _data[i]; }

    constexpr usize size() const { return _size; }

  private:
    usize _size{ 0 };
    std::array<T, N> _data{};
  };

  u32 load_program(std::initializer_list<std::pair<shader_type, std::string_view>> sources);

  u32 load_texture_from_file(const std::string_view path);
  u32 load_texture_from_memory(const void* data, const usize size);

  std::string read_text_file(const std::string_view path);
  std::vector<u8> read_file(const std::string_view path);

  template<typename T>
  T read(std::istream& in) requires (!std::ranges::sized_range<T>) {
    T ret{};
    in.read(reinterpret_cast<char*>(&ret), sizeof(T));
    return ret;
  }

  template<typename R>
  R read(std::istream& in) requires std::ranges::range<R> {

    using value_type = std::ranges::range_value_t<R>;

    R ret{};
    const usize count = read<usize>(in);

    for(const usize i : std::views::iota(usize{0}, count)) {
      if constexpr(requires { R{}.push_back({}); }) {
        ret.push_back(read<value_type>(in));
      } else {
        throw std::runtime_error("Cannot read into range!");
      }
    }

    return ret;
  }


  template <typename T>
  void write(std::ostream& out, const T& data) requires (!std::ranges::sized_range<T>) {
    out.write(reinterpret_cast<const char*>(&data), sizeof(T));
  }

  template <typename T>
  void write(std::ostream& out, const T& data) requires std::ranges::sized_range<T> {
    write(out, data.size());
    for (const auto& e : data) {
      write(out, e);
    }
  }


  f32 random_noise(const glm::vec3 p);

  struct entropic_gradient_color {
    glm::vec4 color{};
    f32 delta{};
    f32 strength{ 1.0f };
    f32 entropy{ 0.0f };
    bool deleted{ false };
  };

  constexpr bool operator<(const entropic_gradient_color& a, const entropic_gradient_color& b) {
    return a.delta < b.delta;
  }

  template<typename T> requires requires(T t) { t* T{ 1.0f }; t + t; }
  T fade(const T& t) { return t * t * t * (t * (t * T(6) - T(15)) + T(10)); }

  using entropic_gradient = static_vector<entropic_gradient_color, 20>;

  glm::vec4 pick_gradient_color(entropic_gradient& grad, const f32 t);


}