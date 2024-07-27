#include "camera.hpp"

namespace bl {

  void camera::update() {
    const f32 y_pos = std::sin(_phi) * _distance;
    const f32 x_pos = std::cos(_phi) * std::sin(_theta) * _distance;
    const f32 z_pos = std::cos(_phi) * std::cos(_theta) * _distance;

    _position = { x_pos, y_pos, z_pos };
    _forward = glm::normalize(-_position);
    _right = glm::normalize(glm::cross(_forward, { 0.0f,  1.0f, 0.0f }));
    _up = glm::cross(_right, _forward);
  }
}