#version 330 core

// Input vertex data, different for all executions of this shader.
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
// Model matrix of each copy of the mesh. The engine draws many copies at once if the shader has it;
// without it, it sends the uniforms M, MV and MVP for each mesh. It uses the locations 3 to 6.
layout(location = 3) in mat4 instanceModel;

// Output vertex data
out vec3 vertexPosition_out;
out vec3 vertexNormal_out;
out vec2 vertexUV_out;

out vec3 normalizedVertexPosition_out;

// Values that stay constant for the whole frame.
uniform mat4 V;
uniform mat4 P;

void main(){
	// Position and normal in the space of the world, like the lights and the camera
	vec4 worldPosition = instanceModel * vec4(vertexPosition, 1);
	vec4 viewPosition = V * worldPosition;
	vertexPosition_out = vec3(worldPosition);
	vertexNormal_out = normalize(transpose(inverse(mat3(instanceModel))) * vertexNormal);
	normalizedVertexPosition_out = normalize(-vec3(viewPosition));
	
	// UV of the vertex. No special space for this one.
	vertexUV_out = vertexUV;

	// Output position of the vertex, in clip space
	gl_Position = P * viewPosition;
}
