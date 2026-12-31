#version 450
layout(set=0,binding=0) uniform sampler2D frame;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
void main(){ colour=textureLod(frame,uv,0.0); }
