#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;

out vec3 fragNormal;
out vec4 fragColor;

uniform mat4 mvp;

void main() {
    fragNormal = vertexNormal;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
