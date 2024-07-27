#version 460 core

uniform sampler2D uTexture;

smooth in vec2 vUv;

out vec4 oColor;

void main() {
    vec3 hdrColor = texture(uTexture, vUv).rgb; 
    vec3 mapped = vec3(1.0) - exp(-hdrColor * 1.0);
    oColor = vec4(mapped, 1.0);
}
