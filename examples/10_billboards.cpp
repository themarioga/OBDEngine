// Rectangles that always face the camera, with two colors: for example, health bars.
#include "example.h"

int main() {
	Example example("Billboards", "SPACE: hide or show the bars");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();

	OBDShaderProgram *program = engine->createShaderProgram("bars", SHADERS "vertexShaderBillboards.glsl", SHADERS "fragmentShaderBillboards.glsl");

	std::vector<OBDSceneNode*> nodes;
	std::vector<OBDObject*> units;
	std::vector<OBDBillboard*> bars;
	for (int i = 0; i < 5; i++) {
		// Each unit and its bar hang from a node, so they move together
		OBDSceneNode *node = engine->createSceneNode();
		nodes.push_back(node);
		units.push_back(engine->createObject(node, 1 + i, "data/sphere.obj", true));

		// Position of its center in the node, and size in units of the world
		OBDBillboard *bar = engine->createBillboard(node, program, glm::vec3(0, 1.6, 0), glm::vec2(2, 0.25));
		bar->setColor(OBDColor(0.35, 0.05, 0.05, 1));
		bar->setFrontColor(OBDColor(0.3, 0.9, 0.3, 1));
		bars.push_back(bar);
	}

	bool visible = true;
	while (example.running()) {
		// Part of the bar with the front color, from 0 to 1
		for (int i = 0; i < 5; i++) {
			bars[i]->setFrontWidth(0.5 + 0.5 * std::sin(example.time + i));
			nodes[i]->setPosition(glm::vec3(3 * i - 6, 0, 1.5 * std::sin(0.7 * example.time + 2 * i)));
		}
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
	for (OBDSceneNode *n : nodes) delete n;
	delete light;
}
