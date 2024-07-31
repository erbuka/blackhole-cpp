#version 460 core

uniform sampler2D uBloom;
uniform sampler2D uTexture;
uniform float uExposure;

smooth in vec2 fUv;

out vec4 oColor;

void main() {
    vec3 hdrColor = texture(uTexture, fUv).rgb + texture(uBloom, fUv).rgb; 
    vec3 mapped = vec3(1.0) - exp(-hdrColor * uExposure);
    oColor = vec4(mapped, 1.0);
}
