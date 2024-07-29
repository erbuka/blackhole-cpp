#version 460 core

layout(location = 0) in vec2 aUv;

smooth out vec2 fUv;

void main() {
  gl_Position = vec4(aUv * 2.0 - 1.0, 0.0, 1.0);
  fUv = aUv;
}