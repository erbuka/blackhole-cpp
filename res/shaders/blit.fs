#version 460 core

uniform sampler2D uTexture;

smooth in vec2 vUv;

out vec4 oColor;

void main() {
    oColor = texture(uTexture, vUv);
}
