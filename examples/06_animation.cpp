// Animations with one model per frame.
#include "example.h"

#define FRAMES 24
#define FRAMES_PER_SECOND 24

int main() {
	Example example("Animation", "SPACE: pause\nR: start again");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(0, 4, 13), glm::vec3(0, 1.5, 0));

	std::vector<std::string> files;
	for (int i = 0; i < FRAMES; i++) {
		char name[32];
		snprintf(name, sizeof(name), "data/jump_%02d.obj", i);
		files.push_back(name);
	}

	// The files are only loaded once, however many animations use them. The first mesh of each file and
	// the first material of the MTL file are used
	std::vector<OBDAnimation*> animations;
	for (int i = 0; i < 4; i++) {
		OBDAnimation *a = engine->createAnimation(files, "data/jump.mtl", true);
		a->setPosition(glm::vec3(3 * i - 4.5, 0, 0));
		a->getMaterial()->setDiffuseColor(OBDColor(0.3 + 0.2 * i, 0.8 - 0.15 * i, 0.4));
		a->setCurrentFrame(i * FRAMES / 4); // Until this or updateFrame are called, nothing is seen
		animations.push_back(a);
	}

	bool paused = false;
	f32 pending = 0;
	while (example.running()) {
		if (example.pressed(GLFW_KEY_SPACE)) paused = !paused;
		if (example.pressed(GLFW_KEY_R)) for (OBDAnimation *a : animations) a->setCurrentFrame(0);

		// updateFrame goes to the next frame, and to the first one after the last. The application
		// decides when, so the speed does not depend on the one of the computer
		if (!paused) pending += example.delta;
		while (pending >= 1.0 / FRAMES_PER_SECOND) {
			for (OBDAnimation *a : animations) a->updateFrame();
			pending -= 1.0 / FRAMES_PER_SECOND;
		}
		example.draw();
	}

	for (OBDAnimation *a : animations) delete a;
	delete light;
}
