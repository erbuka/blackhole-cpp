#include "utility.hpp"

#include <format>
#include <array>
#include <vector>
#include <fstream>
#include <algorithm>
#include <ranges>
#include <memory>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glad/glad.h>

#include <glm/ext.hpp>

namespace bl {

  // Permutation table for noise function, completaly made up, but primes are cool
  static constexpr auto s_permutation = ([] {

    constexpr usize s_samples = 256;

    std::array<u8, 256 * 3> values{};

    std::ranges::generate(values, [state = usize(0)]() mutable {
      state = (state * 592821132889) + (state ^ 222334565193649) + 17461204521323;
      state = std::rotr(state, state & 0x7);
      return static_cast<u8>(state & 0xff);
      });

    // Duplicate the values to make multidimensional noise easier
    std::ranges::copy(values | std::views::take(s_samples), values.begin() + s_samples);
    std::ranges::copy(values | std::views::take(s_samples), values.begin() + 2 * s_samples);

    return values;
    })();


  // Constexpr maps when?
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

    std::unique_ptr < f32, decltype([](f32* ptr) { stbi_image_free(ptr); }) > img_data(stbi_loadf_from_memory(static_cast<const u8*>(data), static_cast<u32>(size), &x, &y, &channels, 4));

    u32 tex;

    glCreateTextures(GL_TEXTURE_2D, 1, &tex);
    glTextureStorage2D(tex, 1, GL_RGBA32F, x, y);

    glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTextureSubImage2D(tex, 0, 0, 0, x, y, GL_RGBA, GL_FLOAT, img_data.get());

    return tex;

  }


  u32 load_shader(const shader_type type, const std::string_view src) {
    const u32 shader = glCreateShader(get_gl_shader_type(type));

    glShaderSource(shader, 1, std::array{ src.data() }.data(), std::array{ static_cast<i32>(src.size()) }.data());
    glCompileShader(shader);

#ifdef _DEBUG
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
#endif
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

#ifdef _DEBUG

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


#endif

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

  f32 random_noise(const glm::vec3 p) {
    static constexpr auto& perm = s_permutation;
    const auto fr = glm::fract(p);

    // TODO: probably I should round the values to the nearest integer
    const glm::u8vec3 f{
       std::numeric_limits<u8>::max() * f64 { fr.x },
       std::numeric_limits<u8>::max() * f64 { fr.y },
       std::numeric_limits<u8>::max() * f64 { fr.z },
    };

    return perm[perm[perm[f.x] + f.y] + f.z] / 255.0f;

  }


  glm::vec4 pick_gradient_color(entropic_gradient& grad, const f32 t) {

    // Returns a tuple with the two colors that are being mixed, the t value between them, and the picked color
    static constexpr auto pick = [](entropic_gradient& grad, const f32 t) -> std::tuple<f32, glm::vec4> {
      if (grad.size() >= 2) {
        for (usize i = 0; i < grad.size() - 1; ++i) {

          const auto c0 = grad[i];
          const auto c1 = grad[i + 1];

          if (t >= c0.delta && t <= c1.delta) {
            const f32 t0 = (t - c0.delta) / (c1.delta - c0.delta);
            const auto picked = glm::mix(c0.color * c0.strength, c1.color * c1.strength, fade(t0));
            const auto entropy = glm::mix(c0.entropy, c1.entropy, fade(t0));
            return std::tuple{ entropy, picked };
          }
        }
      }

      return std::tuple{ 0.0f, glm::vec4{ 0.0f } };
      };


    std::ranges::sort(grad, std::less{});

    const auto tc = glm::clamp(t, 0.0f, 1.0f);

    // Get the entropy of the gradient at the given t
    const f32 entropy = std::get<0>(pick(grad, tc));

    // Compute the offset which is a random value between -1 and 1 multiplied by the entropy
    const f32 offset = entropy * glm::linearRand(-1.0f, 1.0f);

    // Return the color at the given t with the offset
    // Note that if entropy is 0, the offset will be 0 as well, and the color will be the same as the one at t
    return std::get<1>(pick(grad, tc + offset));
  }

}