#pragma once 

#include "utility.hpp"
#include "reflection.hpp"

namespace bl {

  struct config {

    u32 version{ 1 };

    f32 blackhole_radius{ 30.0f };
    f32 blackhole_disk_distance_factor{ 3.0f };
    f32 blackhole_disk_width{ 150.0f };
    f32 blackhole_disk_height{ 5.0f };
    f32 blackhole_disk_lightness{ 0.2f };
    f32 blackhole_disk_rotation_factor{ 0.2f };

    u32 blackhole_disk_noise_volume_width{ 64 }; // The width the the 3D texture, the height and depth are constant

    glm::vec2 blackhole_disk_noise_easing{ 0.35f, 0.75f };

    entropic_gradient blackhole_disk_gradient = {
      entropic_gradient_color{.color = glm::vec4{0.0f, 0.0f, 1.0f, 1.0f}, .delta = {0.0f} },
      entropic_gradient_color{.color = glm::vec4{0.0f, 1.0f, 0.0f, 1.0f}, .delta = {0.2f} },
      entropic_gradient_color{.color = glm::vec4{1.0f, 0.0f, 0.0f, 1.0f}, .delta = {0.4f} },
      entropic_gradient_color{.color = glm::vec4{0.0f, 0.0f, 1.0f, 1.0f}, .delta = {0.6f} },
      entropic_gradient_color{.color = glm::vec4{0.0f, 1.0f, 1.0f, 1.0f}, .delta = {0.8f} },
      entropic_gradient_color{.color = glm::vec4{0.0f}, .delta = {1.0f} },
    };

    f32 bloom_threshold{ 1.0f };
    f32 bloom_knee{ 0.2f };
    f32 bloom_strength{ 1.0f };
    f32 exposure{ 1.0f };

  };

  template<>
  struct reflection_class<config> {
    static constexpr auto field_list = std::tuple{
      &config::version,
      &config::blackhole_disk_distance_factor,
      &config::blackhole_disk_width,
      &config::blackhole_disk_height,
      &config::blackhole_disk_lightness,
      &config::blackhole_disk_rotation_factor,
      &config::blackhole_disk_noise_volume_width,
      &config::blackhole_disk_noise_easing,
      &config::blackhole_disk_gradient,
      &config::bloom_threshold,
      &config::bloom_knee,
      &config::bloom_strength,
      &config::exposure
    };
  };

}