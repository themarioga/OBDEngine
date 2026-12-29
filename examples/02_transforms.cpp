// Move, rotate and scale objects, and group them in scene nodes.
//
// Each entity applies its rotation, then its translation and then its scale, always around the origin
// and with the axes of the world. So the scale also multiplies the position. And its parent goes BEFORE
// it, the other way around than in most engines: the parent places the object, and the rotation of the
// object makes it turn around the origin.
#include "example.h"

int main() {
	Example example("Transforms", "SPACE: hide or show the group");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(0, 7, 13), glm::vec3(0, 0, 0));

	// In the center: it spins and grows
	OBDObject *center = engine->createObject(1, "data/cube.obj", true);

	// To the left and to the right: moved and scaled. The position is divided by the scale because
	// the scale also moves the object
	OBDObject *tall = engine->createObject(2, "data/cube.obj", true);
	glm::vec3 scale(0.5, 2, 0.5);
	tall->setScale(scale);
	tall->setPosition(glm::vec3(-6, 0, 0) / scale);

	OBDObject *tilted = engine->createObject(3, "data/cube.obj", true);
	tilted->setRotation(glm::vec3(0, 0, 45)); // Degrees around each axis
	tilted->setPosition(glm::vec3(6, 0, 0));

	// A group. The node takes its objects 3.5 units away from the origin, and there each one
	// turns around it because of its own rotation
	OBDSceneNode *group = engine->createSceneNode();
	group->setPosition(glm::vec3(3.5, 0, 0));
	group->setScale(glm::vec3(1, 1, 1));
	std::vector<OBDObject*> satellites;
	for (int i = 0; i < 6; i++) {
		OBDObject *o = engine->createObject(group, 1 + i, "data/sphere.obj", true);
		o->rotate(glm::vec3(0, 1, 0), 60 * i);
		o->scale(glm::vec3(1, 0.5, 1));
		satellites.push_back(o);
	}

	bool visible = true;
	f32 size = 1;
	while (example.running()) {
		center->rotate(glm::vec3(0, 1, 0), 40 * example.delta);

		// scale() multiplies the current scale. setScale() is only right the first time it is called
		f32 newSize = 1 + 0.3 * std::sin(2 * example.time);
		center->scale(glm::vec3(newSize / size));
		size = newSize;

		for (OBDObject *o : satellites) o->rotate(glm::vec3(0, 1, 0), 50 * example.delta);

		// Everything under an inactive node is skipped
		if (example.pressed(GLFW_KEY_SPACE)) group->setActive(visible = !visible);
		example.draw();
	}

	for (OBDObject *o : satellites) delete o;
	delete group;
	delete tilted;
	delete tall;
	delete center;
	delete light;
}
