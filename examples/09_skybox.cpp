// A sky around the scene, made of six images.
#include "example.h"

int main() {
	Example example("Skybox");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();

	OBDObject *cube = engine->createObject(1, "data/cube.obj", true);

	// Skyboxes, billboards, images and videos need their own shader. This creates a scene node whose
	// content is drawn with it, and registers the program with the given name
	OBDSceneNode *node = engine->createShaderedSceneNode("sky", SHADERS "vertexShaderSkybox.glsl", SHADERS "fragmentShaderSkybox.glsl");
	// Always in this order: +X, -X, +Y, -Y, +Z and -Z
	std::vector<std::string> images = {
		"data/sky_right.png", "data/sky_left.png", "data/sky_top.png", "data/sky_bottom.png", "data/sky_front.png", "data/sky_back.png",
	};
	OBDSkybox *sky = engine->createSkybox(node, engine->getRegisteredShaderProgram("sky"), images);

	while (example.running()) {
		f32 angle = 0.3 * example.time;
		example.look(glm::vec3(-5 * std::sin(angle), 1, 7 * std::cos(angle)), glm::vec3(0, 1, 0));
		example.draw();
	}

	delete sky;
	delete node;
	delete cube;
	delete light;
}
