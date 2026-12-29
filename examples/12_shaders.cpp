// Your own shaders for a part of the scene. See shaders/vertexShaderToon.glsl and fragmentShaderToon.glsl.
#include "example.h"

int main() {
	Example example("Shaders");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(0, 2, 9), glm::vec3(0, 0, 0));

	// Left: the default shader
	OBDObject *normal = engine->createObject(1, "data/sphere.obj", true);
	normal->setPosition(glm::vec3(-2.5, 0, 0));
	normal->getMaterial("plain")->setDiffuseColor(OBDColor(0.9, 0.6, 0.2));

	// Right: whatever is under this node uses ours. The path must have "vertex" or "fragment": that is how
	// the engine knows the kind of each shader. To use it in the whole scene, call createShaderProgram and
	// setCurrentShaderProgram instead
	OBDSceneNode *node = engine->createShaderedSceneNode("toon", "shaders/vertexShaderToon.glsl", "shaders/fragmentShaderToon.glsl");
	OBDObject *toon = engine->createObject(node, 1, "data/sphere.obj", true);
	toon->setPosition(glm::vec3(2.5, 0, 0));
	toon->getMaterial("plain")->setDiffuseColor(OBDColor(0.9, 0.6, 0.2));

	// If your shader makes it transparent, say so with setTransparent(true) in its material: the engine cannot
	// know it, and has to draw it after what is behind

	// The engine only sends the uniforms that it knows. The rest, with OpenGL
	GLuint program = engine->getRegisteredShaderProgram("toon")->getShaderProgram();
	GLint timeUniform = glGetUniformLocation(program, "time");

	while (example.running()) {
		glUseProgram(program); // engine->draw() activates the default one again
		glUniform1f(timeUniform, example.time);
		example.draw();
	}

	delete toon;
	delete node;
	delete normal;
	delete light;
}
