// The smallest program: a window with a cube that spins. Everything is written here step by step;
// the rest of the examples use example.h for the parts that are always the same.
#include "OBDEngine.h"

int main() {
	// 1. The application creates the window and the OpenGL 3.3 context. The engine only draws in it
	if (!glfwInit()) return 1;
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow *window = glfwCreateWindow(1024, 640, "OBDEngine - Hello", nullptr, nullptr);
	if (window == nullptr) {
		std::cerr << "Error: a window with OpenGL 3.3 could not be created" << std::endl;
		glfwTerminate();
		return 1;
	}
	glfwMakeContextCurrent(window);

	// 2. The engine, with the size of the image in pixels
	int width, height;
	glfwGetFramebufferSize(window, &width, &height);
	OBDEngine *engine = new OBDEngine();
	engine->Init(width, height);

	// 3. The shader that draws the models. There is none by default
	engine->createShaderProgram("default", "../shaders/vertexShader.glsl", "../shaders/fragmentShader.glsl");
	engine->setCurrentShaderProgram("default");

	// 4. A camera (how far it sees and its field of view, in degrees) and a light (color, intensity,
	// ambient and attenuation). Without lights everything is black
	OBDCamera *camera = engine->createCamera(1000, 45);
	camera->setCameraPosition(glm::vec3(0, 3, 6));
	camera->setTargetPosition(glm::vec3(0, 0, 0));
	OBDLight *light = engine->createLight(OBDColor(1, 1, 1, 1), 1, 0.25, 0);
	light->setPosition(glm::vec3(4, 7, 8));

	// 5. A model with its materials and textures. The number identifies it: see 08_picking.cpp
	OBDObject *cube = engine->createObject(1, "data/cube.obj", true);

	// 6. Draw until the window is closed
	double previous = glfwGetTime();
	while (!glfwWindowShouldClose(window)) {
		// If the window has changed, the engine adapts the cameras and the viewport
		int w, h;
		glfwGetFramebufferSize(window, &w, &h);
		if (w != width || h != height) engine->setWindowSize(width = w, height = h);

		double now = glfwGetTime();
		cube->rotate(glm::vec3(0, 1, 0), 45 * (now - previous)); // 45 degrees per second
		previous = now;

		engine->draw();
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// 7. Whatever a create* function returns belongs to the application (except the shader programs).
	// Delete it, and the engine, while the OpenGL context still exists
	delete cube;
	delete light;
	delete camera;
	delete engine;
	glfwTerminate();
	return 0;
}
