#include "bloom.hpp"

#include <ranges>
#include <array>

#include <glad/glad.h>

#include "utility.hpp"


namespace bl {


  u32 bloom::apply(const u32 source, const f32 threshold, const f32 knee, const f32 strength) {
    initialize();

    i32 width, height;
    glGetTextureLevelParameteriv(source, 0, GL_TEXTURE_WIDTH, &width);
    glGetTextureLevelParameteriv(source, 0, GL_TEXTURE_HEIGHT, &height);
    
    assert(width > 0 && height > 0);

    resize(width, height);

    glDisable(GL_DEPTH_TEST);
    glClearColor(0, 0, 0, 0);

    // Prefilter
    glBindFramebuffer(GL_FRAMEBUFFER, _fb_render);

    {
      glNamedFramebufferDrawBuffer(_fb_render, GL_COLOR_ATTACHMENT0);
      glNamedFramebufferTexture(_fb_render, GL_COLOR_ATTACHMENT0, _tx_downsample[0], 0);

      glViewport(0, 0, _width, _height);
      glClear(GL_COLOR_BUFFER_BIT);

      glUseProgram(_prg_prefilter);

      glBindTextureUnit(0, source);

      glUniform1i(glGetUniformLocation(_prg_prefilter, "uSource"), 0);
      glUniform1f(glGetUniformLocation(_prg_prefilter, "uThreshold"), threshold);
      glUniform1f(glGetUniformLocation(_prg_prefilter, "uKnee"), knee);
      
      glBindVertexArray(_quad_va);
      glDrawArrays(GL_TRIANGLES, 0, 6);

    }

    // Downsample
    {
      for (const usize i : std::views::iota(usize{ 1 }, _tx_downsample.size())) {
        glNamedFramebufferTexture(_fb_render, GL_COLOR_ATTACHMENT0, _tx_downsample[i], 0);
        glViewport(0, 0, _sizes[i].x, _sizes[i].y);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(_prg_downsample);
        glBindTextureUnit(0, _tx_downsample[i - 1]);
        
        glUniform1i(glGetUniformLocation(_prg_downsample, "uSource"), 0);
        glUniform1f(glGetUniformLocation(_prg_downsample, "uStrength"), strength);

        glBindVertexArray(_quad_va);
        glDrawArrays(GL_TRIANGLES, 0, 6);

      }
    }

    // Upsample 
    {
      for (const usize i: std::views::iota(usize{ 0 }, _tx_upsample.size() - 1) | std::views::reverse) {
        glNamedFramebufferTexture(_fb_render, GL_COLOR_ATTACHMENT0, _tx_upsample[i], 0);
        glViewport(0, 0, _sizes[i].x, _sizes[i].y);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(_prg_upsample);
        glBindTextureUnit(0, _tx_upsample[i + 1]);
        glBindTextureUnit(1, _tx_downsample[i]);

        glUniform1i(glGetUniformLocation(_prg_upsample, "uPrevious"), 0);
        glUniform1i(glGetUniformLocation(_prg_upsample, "uPrefilter"), 1);

        glBindVertexArray(_quad_va);
        glDrawArrays(GL_TRIANGLES, 0, 6);

      }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return _tx_upsample[0];
  }

  void bloom::resize(const u32 width, const u32 height) {

    // Size is the same as before, no action needed
    if (_width == width && _height == height)
      return;

    // Delete the current textures
    glDeleteTextures(static_cast<u32>(_tx_downsample.size()), _tx_downsample.data());
    glDeleteTextures(static_cast<u32>(_tx_upsample.size()), _tx_upsample.data());

    _tx_upsample.clear();
    _tx_downsample.clear();
    _sizes.clear();


    auto cw = width;
    auto ch = height;

    while (cw >= 1 && ch >= 1) {
      _sizes.push_back({ cw, ch });
      
      {
        u32 tex;
        glCreateTextures(GL_TEXTURE_2D, 1, &tex);
        glTextureStorage2D(tex, 1, GL_RGB16F, cw, ch);

        glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        _tx_upsample.push_back(tex);

      }

      {
        u32 tex;
        glCreateTextures(GL_TEXTURE_2D, 1, &tex);
        glTextureStorage2D(tex, 1, GL_RGB16F, cw, ch);

        glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        _tx_downsample.push_back(tex);

      }

      cw /= 2;
      ch /= 2;

    }

    _width = width;
    _height = height;

  }

  void bloom::initialize() {
    
    if (_initialized) {
      return;
    }

    _prg_prefilter = load_program({
      { shader_type::vertex, read_text_file("res/shaders/blit.vs")},
      { shader_type::fragment, read_text_file("res/shaders/bloom_pre.fs")},
      });
    
    _prg_downsample = load_program({
      { shader_type::vertex, read_text_file("res/shaders/blit.vs")},
      { shader_type::fragment, read_text_file("res/shaders/bloom_ds.fs")},
      });

    _prg_upsample = load_program({
      { shader_type::vertex, read_text_file("res/shaders/blit.vs")},
      { shader_type::fragment, read_text_file("res/shaders/bloom_us.fs")},
    });

    glCreateFramebuffers(1, &_fb_render);

    // FS quad
    {
      std::array<glm::vec2, 6> vertices = {
        glm::vec2{ 0.0f, 0.0f },
        glm::vec2{ 1.0f, 0.0f },
        glm::vec2{ 1.0f, 1.0f },

        glm::vec2{ 0.0f, 0.0f },
        glm::vec2{ 1.0f, 1.0f },
        glm::vec2{ 0.0f, 1.0f },
      };

      glCreateBuffers(1, &_quad_vb);
      glBindBuffer(GL_ARRAY_BUFFER, _quad_vb);
      glNamedBufferData(_quad_vb, sizeof(glm::vec2) * vertices.size(), vertices.data(), GL_STATIC_DRAW);

      glCreateVertexArrays(1, &_quad_va);
      glVertexArrayVertexBuffer(_quad_va, 0, _quad_vb, 0, sizeof(glm::vec2));

      glEnableVertexArrayAttrib(_quad_va, 0);
      glVertexArrayAttribBinding(_quad_va, 0, 0);
      glVertexArrayAttribFormat(_quad_va, 0, 2, GL_FLOAT, GL_FALSE, 0);


    }



    _initialized = true;
  }

  bloom::~bloom() {
    glDeleteFramebuffers(1, &_fb_render);
    glDeleteBuffers(1, &_quad_vb);  
    glDeleteVertexArrays(1, &_quad_va);
    glDeleteProgram(_prg_prefilter);
    glDeleteProgram(_prg_downsample);
    glDeleteProgram(_prg_upsample);
    glDeleteTextures(static_cast<u32>(_tx_downsample.size()), _tx_downsample.data());
    glDeleteTextures(static_cast<u32>(_tx_upsample.size()), _tx_upsample.data());
  }


}

