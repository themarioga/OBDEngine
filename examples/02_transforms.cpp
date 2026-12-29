// Move, rotate and scale objects, and group them in scene nodes.
//
// Each entity is scaled, then rotated and then moved, so it always turns and grows around its own center,
// whatever the order of the calls. Its position is relative to its scene node: if the node moves, turns or
// grows, everything under it does it too.
#include "example.h"

int main() {
	Example example("Transforms", "SPACE: hide or show the group");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(0, 7, 13), glm::vec3(0, 0, 0));

	// In the center: it spins and grows
	OBDObject *center = engine->createObject(1, "data/cube.obj", true);

	// To the left and to the right
	OBDObject *tall = engine->createObject(2, "data/cube.obj", true);
	tall->setScale(glm::vec3(0.5, 2, 0.5));
	tall->setPosition(glm::vec3(-6, 0, 0));

	OBDObject *tilted = engine->createObject(3, "data/cube.obj", true);
	tilted->setRotation(glm::vec3(0, 0, 45)); // Degrees around each axis
	tilted->setPosition(glm::vec3(6, 0, 0));

	// A group in a circle around its node, which makes all of them turn together
	OBDSceneNode *group = engine->createSceneNode();
	std::vector<OBDObject*> satellites;
	for (int i = 0; i < 6; i++) {
		OBDObject *o = engine->createObject(group, 1 + i, "data/sphere.obj", true);
		f32 angle = glm::radians(60.0f * i);
		o->setPosition(glm::vec3(3.5 * std::cos(angle), 0, 3.5 * std::sin(angle)));
		o->scale(glm::vec3(1, 0.5, 1));
		satellites.push_back(o);
	}

	// Nodes can hang from other nodes: this one turns around the first satellite, which turns around the center.
	// It hangs from the group and not from the satellite, because objects cannot have children
	OBDSceneNode *orbit = engine->createSceneNode(group);
	orbit->setPosition(satellites[0]->getPosition());
	OBDObject *moon = engine->createObject(orbit, 1, "data/sphere.obj", true);
	moon->setPosition(glm::vec3(0, 1.3, 0));
	moon->setScale(glm::vec3(0.3));

	bool visible = true;
	while (example.running()) {
		center->rotate(glm::vec3(0, 1, 0), 40 * example.delta);

		// setScale() replaces the current scale, and scale() multiplies it
		center->setScale(glm::vec3(1 + 0.3 * std::sin(2 * example.time)));

		group->rotate(glm::vec3(0, 1, 0), 50 * example.delta);
		orbit->rotate(glm::vec3(1, 0, 0), 200 * example.delta);

		// Everything under an inactive node is skipped
		if (example.pressed(GLFW_KEY_SPACE)) group->setActive(visible = !visible);
		example.draw();
	}

	delete moon;
	delete orbit;
	for (OBDObject *o : satellites) delete o;
	delete group;
	delete tilted;
	delete tall;
	delete center;
	delete light;
}
