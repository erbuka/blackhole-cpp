#pragma once

#include "types.hpp"
#include <glm/glm.hpp>

namespace bl {
  struct camera {
  private:
    glm::vec3 _forward{ 0.0f, 0.0f, -1.0f },
      _up{ 0.0, 1.0f, 0.0f },
      _right{ 1.0f, 0.0f, 0.0f },
      _position{};

    f32 _distance{ 500.0f }, _theta{ 0.0f }, _phi{ 0.0f }, _tilt {0.0f};

  public:

    camera() { update(); }


    void move(const f32 d) { _distance += d; }
    void rotate_x(const f32 radians) { _theta += radians; }
    void rotate_y(const f32 radians) { _phi += radians; }

    void tilt(const f32 radians) { _tilt = radians; }

    void update();


    [[nodiscard]] f32 get_distance() const { return _distance; } 

    [[nodiscard]] const glm::vec3& position() const { return _position; }
    [[nodiscard]] const glm::vec3& forward() const { return _forward; }
    [[nodiscard]] const glm::vec3& right() const { return _right; }
    [[nodiscard]] const glm::vec3& up() const { return _up; }

  };
}