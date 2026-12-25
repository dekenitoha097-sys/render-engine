#version 450 core

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inColor;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vertexColor;

void main() {
    gl_Position = uProjection * uView * uModel * vec4(inPosition, 1.0);
    vertexColor = inColor;
}
