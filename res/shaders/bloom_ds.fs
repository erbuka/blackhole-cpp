#version 460 core

uniform sampler2D uSource;
uniform float uStrength;

in vec2 fUv;

out vec4 oColor;

void main() {
    vec2 s = 1.0 / vec2(textureSize(uSource, 0));

    vec3 tl = texture(uSource, fUv + vec2(-s.x, +s.y)).rgb * 0.9;
    vec3 tr = texture(uSource, fUv + vec2(+s.x, +s.y)).rgb * 0.9;
    vec3 bl = texture(uSource, fUv + vec2(-s.x, -s.y)).rgb * 0.9;
    vec3 br = texture(uSource, fUv + vec2(+s.x, -s.y)).rgb * 0.9;

    oColor = vec4((tl + tr + bl + br) / 4.0 * uStrength,  1.0);
}