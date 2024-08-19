#pragma once


#include <initializer_list>
#include <string_view>
#include <tuple>
#include <span>
#include <vector>
#include <fstream>
#include <ranges>
#include <map>

#include <json/json.hpp>
#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include "types.hpp"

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

    for([[maybe_unused]] const usize i : std::views::iota(usize{0}, count)) {
      if constexpr(requires { R{}.push_back(value_type{}); }) {
        ret.push_back(read<value_type>(in));
      } else {
        throw std::runtime_error("I know I've been lazy here");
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

  template<typename T> requires requires(T t) { t* T{ 1.0f }; t + t; }
  T fade(const T& t) { return t * t * t * (t * (t * T(6) - T(15)) + T(10)); }

  struct entropic_gradient_color {
    glm::vec4 color{};
    f32 delta{};
    f32 strength{ 1.0f };
    f32 entropy{ 0.0f };
    bool deleted{ false };
  };

  constexpr bool operator<(const entropic_gradient_color& a, const entropic_gradient_color& b) { return a.delta < b.delta; }


  using entropic_gradient = std::vector<entropic_gradient_color>;

  glm::vec4 pick_gradient_color(entropic_gradient& grad, const f32 t);


}

template<typename V>
struct json::serializer<std::map<std::string, V>> {
  value to_json(const std::map<std::string, V>& map) {
    json::object result;
    for (const auto& [k, v] : map) {
      result[k] = value(v);
    }
    return result;
  }

  std::map<std::string, V> from_json(const value& val) {
    std::map<std::string, V> result;
    for (const auto& [k, v] : val.get<json::object>()) {
      result[k] = v.get<V>();
    }
    return result;
  }
};

template<typename T>
struct json::serializer<std::vector<T>> {
  static value to_json(const std::vector<T>& vec) {
    array result;
    for (const T& e : vec) {
      result.push_back(value(e));
    }
    return result;
  }

  static std::vector<T> from_json(const value& val) {
    std::vector<T> result;
    for (const value& e : val.get<array>()) {
      result.push_back(e.get<T>());
    }
    return result;
  }
};

template<glm::length_t N, typename T, glm::qualifier Q>
struct json::serializer<glm::vec<N, T, Q>> {
  static value to_json(const glm::vec<N, T, Q>& v) {
    array result;
    for (glm::length_t i = 0; i < N; ++i) {
      result.push_back(glm::value_ptr(v)[i]);
    }
    return result;
  }

  static glm::vec<N, T, Q> from_json(const value& val) {
    glm::vec<N, T, Q> result;
    for (glm::length_t i = 0; i < N; ++i) {
      val[i].get<number>().into(glm::value_ptr(result)[i]);
    }
    return result;
  }
};


template<>
struct json::serializer<bl::entropic_gradient_color> {
  static value to_json(const bl::entropic_gradient_color& color) {
    json::object result;
    result["color"] = color.color;
    result["delta"] = color.delta;
    result["strength"] = color.strength;
    result["entropy"] = color.entropy;
    return result;
  }

  static bl::entropic_gradient_color from_json(const value& val) {
    bl::entropic_gradient_color color;
    color.color = val["color"].get<glm::vec4>();
    val["delta"].get<number>().into(color.delta);
    val["strength"].get<number>().into(color.strength);
    val["entropy"].get<number>().into(color.entropy);
    return color;
  }
};
