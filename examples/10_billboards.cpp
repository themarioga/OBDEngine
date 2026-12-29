// Rectangles that always face the camera, with two colors: for example, health bars.
#include "example.h"

int main() {
	Example example("Billboards", "SPACE: hide or show the bars");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();

	OBDSceneNode *node = engine->createShaderedSceneNode("bars", SHADERS "vertexShaderBillboards.glsl", SHADERS "fragmentShaderBillboards.glsl");
	OBDShaderProgram *program = engine->getRegisteredShaderProgram("bars");

	std::vector<OBDObject*> units;
	std::vector<OBDBillboard*> bars;
	for (int i = 0; i < 5; i++) {
		glm::vec3 position(3 * i - 6, 0, 0);
		OBDObject *unit = engine->createObject(1 + i, "data/sphere.obj", true);
		unit->setPosition(position);
		units.push_back(unit);

		// Position of its center and size, both in units of the world. The transformations of the
		// scene node do not affect it
		OBDBillboard *bar = engine->createBillboard(node, program, position + glm::vec3(0, 1.6, 0), glm::vec2(2, 0.25));
		bar->setColor(OBDColor(0.35, 0.05, 0.05, 1));
		bar->setFrontColor(OBDColor(0.3, 0.9, 0.3, 1));
		bars.push_back(bar);
	}

	bool visible = true;
	while (example.running()) {
		// Part of the bar with the front color, from 0 to 1
		for (int i = 0; i < 5; i++) bars[i]->setFrontWidth(0.5 + 0.5 * std::sin(example.time + i));
		if (example.pressed(GLFW_KEY_SPACE)) {
			visible = !visible;
			for (OBDBillboard *b : bars) b->setActive(visible);
		}
		f32 angle = 0.8 * std::sin(0.5 * example.time);
		example.look(glm::vec3(14 * std::sin(angle), 5, 14 * std::cos(angle)), glm::vec3(0, 0, 0));
		example.draw();
	}

	for (OBDBillboard *b : bars) delete b;
	for (OBDObject *o : units) delete o;
	delete node;
	delete light;
}
