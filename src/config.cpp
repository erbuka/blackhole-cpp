#include "config.hpp"


namespace json {

  value serializer<bl::config>::to_json(const bl::config& cfg) {
    json::object result;
    result["version"] = cfg.version;
    result["blackhole_disk_distance_factor"] = cfg.blackhole_disk_distance_factor;
    result["blackhole_disk_width"] = cfg.blackhole_disk_width;
    result["blackhole_disk_height"] = cfg.blackhole_disk_height;
    result["blackhole_disk_lightness"] = cfg.blackhole_disk_lightness;
    result["blackhole_disk_rotation_factor"] = cfg.blackhole_disk_rotation_factor;
    result["blackhole_disk_noise_volume_width"] = cfg.blackhole_disk_noise_volume_width;
    result["blackhole_disk_noise_easing"] = cfg.blackhole_disk_noise_easing;
    result["blackhole_disk_gradient"] = cfg.blackhole_disk_gradient;
    result["background_multiplier"] = cfg.background_multiplier;
    result["bloom_threshold"] = cfg.bloom_threshold;
    result["bloom_knee"] = cfg.bloom_knee;
    result["bloom_strength"] = cfg.bloom_strength;
    result["exposure"] = cfg.exposure;
    result["camera_tilt"] = cfg.camera_tilt;
    return result;
  }

  bl::config serializer<bl::config>::from_json(const value& val) {
    bl::config cfg;
    val["version"].get<number>().into(cfg.version);
    val["blackhole_disk_distance_factor"].get<number>().into(cfg.blackhole_disk_distance_factor);
    val["blackhole_disk_width"].get<number>().into(cfg.blackhole_disk_width);
    val["blackhole_disk_height"].get<number>().into(cfg.blackhole_disk_height);
    val["blackhole_disk_lightness"].get<number>().into(cfg.blackhole_disk_lightness);
    val["blackhole_disk_rotation_factor"].get<number>().into(cfg.blackhole_disk_rotation_factor);
    val["blackhole_disk_noise_volume_width"].get<number>().into(cfg.blackhole_disk_noise_volume_width);
    val["blackhole_disk_noise_easing"].into(cfg.blackhole_disk_noise_easing);
    val["blackhole_disk_gradient"].into(cfg.blackhole_disk_gradient);
    val["background_multiplier"].get<json::number>().into(cfg.background_multiplier);
    val["bloom_threshold"].get<number>().into(cfg.bloom_threshold);
    val["bloom_knee"].get<number>().into(cfg.bloom_knee);
    val["bloom_strength"].get<number>().into(cfg.bloom_strength);
    val["exposure"].get<number>().into(cfg.exposure);

    if(cfg.version > 1) {
      val["camera_tilt"].get<number>().into(cfg.camera_tilt); 
    }

    return cfg;
  }
}