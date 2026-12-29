#version 330 core

// Data of the models: always in these locations
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
// Model matrix, in the locations 3 to 6. Without it, declare the uniforms M, MV or MVP
layout(location = 3) in mat4 instanceModel;

out vec3 position;
out vec3 normal;

// Sent by the engine
uniform mat4 V;
uniform mat4 P;

// Sent by the example
uniform float time;

void main(){
	vec3 waves = vertexPosition + vertexNormal * 0.08 * sin(8 * vertexPosition.y + 4 * time);
	vec4 world = instanceModel * vec4(waves, 1);
	position = world.xyz;
	normal = transpose(inverse(mat3(instanceModel))) * vertexNormal;
	gl_Position = P * V * world;
}
