// What every example but 01_hello repeats: a window, the engine, its default shader and a camera.
// It is not part of the engine: see 01_hello.cpp for the same steps one by one.
#pragma once

#include "OBDEngine.h"

#define SHADERS "../shaders/"

struct Example {
	GLFWwindow *window;
	OBDEngine *engine;
	OBDCamera *camera;

	i32 width, height;
	// Seconds since the start, and since the previous frame
	f32 time, delta;

	Example(std::string title, std::string controls = "") : time(0), delta(0) {
		if (!glfwInit()) fail("GLFW could not start");
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
		glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
		glfwWindowHint(GLFW_SAMPLES, 4);
		window = glfwCreateWindow(1024, 640, ("OBDEngine - " + title).c_str(), nullptr, nullptr);
		if (window == nullptr) fail("A window with OpenGL 3.3 could not be created");
		glfwMakeContextCurrent(window);
		glfwSwapInterval(1);

		// In pixels: some screens have more than one per unit of the window
		glfwGetFramebufferSize(window, &width, &height);
		glViewport(0, 0, width, height);
		engine = new OBDEngine();
		engine->Init(width, height);
		engine->setClearColor(OBDColor(0.12, 0.14, 0.18, 1));
		engine->createShaderProgram("default", SHADERS "vertexShader.glsl", SHADERS "fragmentShader.glsl");
		engine->setCurrentShaderProgram("default");
		camera = engine->createCamera(1000, 45);

		std::cout << title << std::endl << controls << (controls.empty() ? "" : "\n") << "ESC: exit" << std::endl;
	}

	// Delete the objects of the scene before: they need the OpenGL context to free their buffers
	~Example() {
		delete camera;
		delete engine;
		glfwTerminate();
	}

	void look(glm::vec3 from, glm::vec3 to) {
		camera->setCameraPosition(from);
		camera->setTargetPosition(to);
	}

	// A white light, up and to the right of the origin. The caller has to delete it
	OBDLight *createLight() {
		OBDLight *light = engine->createLight(OBDColor(1, 1, 1, 1), 1, 0.25, 0);
		light->setPosition(glm::vec3(8, 14, 16));
		return light;
	}

	// Call it once per frame, before updating the scene
	bool running() {
		glfwPollEvents();
		// The engine does not know when the window changes
		int w, h;
		glfwGetFramebufferSize(window, &w, &h);
		if (w > 0 && h > 0 && (w != width || h != height)) engine->setWindowSize(width = w, height = h);
		f32 now = glfwGetTime();
		delta = now - time;
		time = now;
		return !glfwWindowShouldClose(window) && glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS;
	}

	void draw() {
		engine->draw();
		glfwSwapBuffers(window);
	}

	// Only true in the frame in which the key goes down
	bool pressed(int key) {
		return edge(key, glfwGetKey(window, key) == GLFW_PRESS);
	}

	bool clicked() {
		return edge(-1, glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
	}

	// Position of the mouse in pixels, from the top left corner
	glm::vec2 mouse() {
		double x, y;
		int w, h;
		glfwGetCursorPos(window, &x, &y);
		glfwGetWindowSize(window, &w, &h);
		return glm::vec2(x * width / w, y * height / h);
	}

private:
	std::map<int, bool> down;

	bool edge(int key, bool now) {
		bool before = down[key];
		down[key] = now;
		return now && !before;
	}

	void fail(std::string message) {
		std::cerr << "Error: " << message << std::endl;
		glfwTerminate();
		exit(1);
	}
};
