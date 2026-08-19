#pragma once 

#include <json/json.hpp>

#include "utility.hpp"

namespace bl {

  struct config {

    u32 version{ 2 };

    f32 blackhole_radius{ 30.0f };
    f32 blackhole_disk_distance_factor{ 3.0f };
    f32 blackhole_disk_width{ 150.0f };
    f32 blackhole_disk_height{ 5.0f };
    f32 blackhole_disk_lightness{ 0.2f };
    f32 blackhole_disk_rotation_factor{ 0.2f };

    u64 blackhole_disk_noise_volume_width{ 64 }; // The width the the 3D texture, the height and depth are constant

    glm::vec2 blackhole_disk_noise_easing{ 0.35f, 0.75f };

    entropic_gradient blackhole_disk_gradient = {
      entropic_gradient_color{.color = glm::vec4{0.0f, 0.0f, 1.0f, 1.0f}, .delta = {0.0f} },
      entropic_gradient_color{.color = glm::vec4{0.0f, 1.0f, 0.0f, 1.0f}, .delta = {0.2f} },
      entropic_gradient_color{.color = glm::vec4{1.0f, 0.0f, 0.0f, 1.0f}, .delta = {0.4f} },
      entropic_gradient_color{.color = glm::vec4{0.0f, 0.0f, 1.0f, 1.0f}, .delta = {0.6f} },
      entropic_gradient_color{.color = glm::vec4{0.0f, 1.0f, 1.0f, 1.0f}, .delta = {0.8f} },
      entropic_gradient_color{.color = glm::vec4{0.0f}, .delta = {1.0f} },
    };

    f32 background_multiplier{ 10.0f };
    f32 bloom_threshold{ 1.0f };
    f32 bloom_knee{ 0.2f };
    f32 bloom_strength{ 1.0f };
    f32 exposure{ 1.0f };

    f32 camera_tilt{0.0f};

  };

}

template<>
struct json::serializer<bl::config> {
  value to_json(const bl::config& cfg);
  bl::config from_json(const value& val);
};