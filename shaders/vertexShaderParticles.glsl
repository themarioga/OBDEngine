#version 330 core

layout(location = 0) in vec3 vertexPosition_worldspace; // Already facing the camera
layout(location = 1) in vec4 vertexColor;
layout(location = 2) in vec2 vertexUV;

out vec4 color;
out vec2 UV;

uniform mat4 VP; // View-Projection matrix

void main(){
	gl_Position = VP * vec4(vertexPosition_worldspace, 1.0f);
	color = vertexColor;
	UV = vertexUV;
}
