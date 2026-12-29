// Several cameras, perspective and parallel projections, and field of view. Change the size of
// the window: the cameras adapt when example.h calls engine->setWindowSize().
#include "example.h"

int main() {
	Example example("Cameras", "1: orbit\n2: parallel, from above\n3: inside the scene\nUP, DOWN: field of view of the cameras 1 and 3");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();

	// How far each one sees and its field of view
	OBDCamera *orbit = example.camera;
	OBDCamera *above = engine->createCamera(100, 45);
	OBDCamera *inside = engine->createCamera(100, 70);
	OBDCamera *cameras[] = {orbit, above, inside};

	orbit->setTargetPosition(glm::vec3(0, 0, 0));

	// Not exactly from above: the up direction of the cameras is always the Y axis
	above->setParallelProjection(30); // Units of the world from top to bottom
	above->setCameraPosition(glm::vec3(0, 30, 0.01));
	above->setTargetPosition(glm::vec3(0, 0, 0));
	inside->setCameraPosition(glm::vec3(0, 0.5, 0));

	std::vector<OBDObject*> objects;
	for (int x = -3; x <= 3; x++) for (int z = -3; z <= 3; z++) {
		if (x == 0 && z == 0) continue;
		OBDObject *o = engine->createObject(objects.size() + 1, (x + z) % 2 ? "data/cube.obj" : "data/sphere.obj", true);
		o->setPosition(glm::vec3(4 * x, 0, 4 * z));
		objects.push_back(o);
	}

	int current = 0;
	while (example.running()) {
		// If several cameras are active the last one wins, so leave only one
		for (int i = 0; i < 3; i++) if (example.pressed(GLFW_KEY_1 + i)) current = i;
		for (int i = 0; i < 3; i++) cameras[i]->setActive(i == current);

		f32 zoom = 0;
		if (glfwGetKey(example.window, GLFW_KEY_UP) == GLFW_PRESS) zoom -= 30 * example.delta;
		if (glfwGetKey(example.window, GLFW_KEY_DOWN) == GLFW_PRESS) zoom += 30 * example.delta;
		if (zoom != 0) cameras[current]->setFov(glm::clamp(cameras[current]->getFov() + zoom, 15.0f, 100.0f));

		f32 angle = 0.4 * example.time;
		orbit->setCameraPosition(glm::vec3(25 * std::sin(angle), 14, 25 * std::cos(angle)));
		inside->setTargetPosition(glm::vec3(std::sin(angle), 0.4, -std::cos(angle)));
		example.draw();
	}

	for (OBDObject *o : objects) delete o;
	delete inside;
	delete above;
	delete light;
}
