#version 330 core

in vec4 color;
in vec2 UV; // From (0, 0) to (1, 1) in each particle

out vec4 outColor;

void main(){
	// A circle with soft edges
	float radius = 2.0 * length(UV - vec2(0.5));
	outColor = vec4(color.rgb, color.a * (1.0 - smoothstep(0.4, 1.0, radius)));
}
