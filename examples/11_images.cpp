// Images on the screen, over the scene: lives in a corner and a mark that follows an object.
#include "example.h"

#define IMAGE "data/heart.png"

int main() {
	Example example("Images", "SPACE: lose a life");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(0, 3, 12), glm::vec3(0, 0, 0));

	OBDObject *cube = engine->createObject(1, "data/cube.obj", true);

	OBDSceneNode *node = engine->createShaderedSceneNode("images", SHADERS "vertexShaderImageVideo.glsl", SHADERS "fragmentShaderImageVideo.glsl");
	OBDShaderProgram *program = engine->getRegisteredShaderProgram("images");

	std::vector<OBDImage*> lives;
	for (int i = 0; i < 3; i++) {
		OBDImage *life = engine->createImage(node, program, IMAGE);
		// Without a position it fills the screen. In pixels, from the top left corner to the center of the image
		life->setScreenPosition(glm::vec2(50 + 75 * i, 50));
		lives.push_back(life);
	}
	OBDImage *mark = engine->createImage(node, program, IMAGE);

	int left = 3;
	while (example.running()) {
		if (example.pressed(GLFW_KEY_SPACE)) left = left > 0 ? left - 1 : 3;
		for (int i = 0; i < 3; i++) lives[i]->setActive(i < left);

		glm::vec3 position(5 * std::sin(example.time), 0, 0);
		cube->setPosition(position);

		// Where a point of the world is on the screen, in pixels from the top left corner. It uses
		// the camera of the last frame, so there is nothing to ask before the first one
		glm::vec3 screen = engine->getScreenPositionFromWorld(position + glm::vec3(0, 2.2, 0));
		mark->setScreenPosition(glm::vec2(screen));
		example.draw();
	}

	delete mark;
	for (OBDImage *l : lives) delete l;
	delete node;
	delete cube;
	delete light;
}
