#version 460 core

uniform sampler2D uSource;
uniform float uThreshold;
uniform float uKnee;

in vec2 fUv;

out vec4 oColor;

void main() {
    vec3 color = texture(uSource, fUv).rgb;
    float luma = dot(vec3(0.299, 0.587, 0.114), color);
    oColor = vec4(smoothstep(uThreshold - uKnee, uThreshold + uKnee, luma) * color,  1.0);
}