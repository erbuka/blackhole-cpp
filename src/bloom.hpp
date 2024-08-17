#pragma once

#include <vector>

#include <glm/glm.hpp>
#include <types.hpp>

namespace bl {

  class bloom {
  public:
    bloom() = default;
    ~bloom();

    bloom(const bloom&) = delete;
    bloom& operator=(const bloom&) = delete;

    u32 apply(const u32 source, const f32 threshold, const f32 knee, const f32 strength);

  private:

    void initialize();
    void resize(const u32 width, const u32 height);

    bool _initialized{ false };

    u32 _width{}, _height{};
    u32 _fb_render{};
    u32 _quad_va{}, _quad_vb{};
    u32 _prg_prefilter{}, _prg_downsample{}, _prg_upsample{};
    std::vector<u32> _tx_downsample;
    std::vector<u32> _tx_upsample;
    std::vector<glm::uvec2> _sizes;
  };

}
