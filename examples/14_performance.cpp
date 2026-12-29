// Thousands of objects. The engine skips the ones out of the view, and draws the copies of a model that
// have the same material with a single call. The title of the window shows the time of each frame.
#include "example.h"

#define SIDE 60

int main() {
	Example example("Performance", "C: skip the meshes out of the view\nS: draw together the meshes with the same material");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	light->setType(OBDEnums::LIGHT_DIRECTIONAL);
	light->setPosition(glm::vec3(-1, -2, -1.5));
	glfwSwapInterval(0); // Do not wait for the screen, to measure

	// The resource manager loads each model once: the copies share its geometry
	std::vector<OBDObject*> objects;
	for (int x = 0; x < SIDE; x++) for (int z = 0; z < SIDE; z++) {
		// 0: they are not going to be selected, so they do not need a bounding box
		OBDObject *o = engine->createObject(0, (x * 7 + z * 3) % 5 ? "data/cube.obj" : "data/sphere.obj", true);
		o->rotate(glm::vec3(0, 1, 0), 37 * x + 71 * z);
		o->setPosition(glm::vec3(4 * (x - SIDE / 2), std::sin(0.5 * x) + std::cos(0.4 * z), 4 * (z - SIDE / 2)));
		objects.push_back(o);
	}

	int frames = 0;
	f32 since = 0;
	while (example.running()) {
		// Both are enabled by default. The second one also makes the single calls possible
		if (example.pressed(GLFW_KEY_C)) engine->setFrustumCulling(!engine->getFrustumCulling());
		if (example.pressed(GLFW_KEY_S)) engine->setMeshSorting(!engine->getMeshSorting());

		f32 angle = 0.2 * example.time;
		example.look(glm::vec3(0, 12, 0), glm::vec3(30 * std::sin(angle), 0, 30 * std::cos(angle)));
		example.draw();

		frames++;
		if (example.time - since >= 0.5) {
			std::ostringstream title;
			title << objects.size() << " objects - " << 1000 * (example.time - since) / frames << " ms - culling "
				<< (engine->getFrustumCulling() ? "on" : "off") << " - sorting " << (engine->getMeshSorting() ? "on" : "off");
			glfwSetWindowTitle(example.window, title.str().c_str());
			since = example.time;
			frames = 0;
		}
	}

	for (OBDObject *o : objects) delete o;
	delete light;
}
