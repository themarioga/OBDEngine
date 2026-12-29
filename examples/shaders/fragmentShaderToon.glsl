#version 330 core

#define MAX_LIGHTS 10

struct Light {
	vec4 position;
	vec4 intensity;
	float ambient;
	float attenuation;
	int type;
};

// The engine fills these blocks, which must have these names and this content
layout (std140) uniform LightBuffer {
	Light lights[MAX_LIGHTS];
};
layout (std140) uniform MaterialBuffer {
	vec4 ambientColor;
	vec4 diffuseColor;
	vec4 specularColor;
	float shininess;
};
uniform int lightAmount;
uniform vec3 cameraPosition;

in vec3 position;
in vec3 normal;

out vec4 color;

void main(){
	vec3 n = normalize(normal);
	vec3 result = vec3(0);
	for (int i = 0; i < lightAmount; i++) {
		// Point lights, in coordinates of the world
		float diffuse = max(0, dot(n, normalize(lights[i].position.xyz - position)));
		// Only four tones
		result += diffuseColor.rgb * lights[i].intensity.rgb * (lights[i].ambient + ceil(diffuse * 3) / 3);
	}
	// Dark outline
	if (dot(n, normalize(cameraPosition - position)) < 0.3) result = vec3(0);
	color = vec4(result, 1);
}
