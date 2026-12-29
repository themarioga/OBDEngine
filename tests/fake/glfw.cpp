// GLFW without a window, to run the examples: the real OpenGL draws in memory with the software renderer.
// The time advances 1/60 s per frame. After FRAMES frames the window closes. In the first half nothing is
// touched, and the last image is saved in the file IMAGE; in the second one every key the example asks for
// is pressed, and the mouse clicks the center of the window.
#include <cstdint>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#define GLFW_INCLUDE_GL3
#include <GLFW/glfw3.h>

#include "../check.h"
#include "../gl_context.h"

static int width, height, frame = 0, frames = 60;

static std::vector<unsigned char> readImage() {
	std::vector<unsigned char> p(width * height * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_BGR, GL_UNSIGNED_BYTE, p.data());
	return p;
}

// It is not checked against a reference, but it cannot be empty
static void checkImage() {
	std::vector<unsigned char> p = readImage();
	int different = 0;
	for (size_t i = 0; i < p.size(); i += 3) different += !std::equal(&p[i], &p[i] + 3, &p[0]);
	CHECK(different > width * height / 100);

	const char *path = getenv("IMAGE");
	if (!path) return;
	unsigned char header[18] = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, (unsigned char) width, (unsigned char) (width >> 8),
		(unsigned char) height, (unsigned char) (height >> 8), 24, 0};
	std::ofstream f(path, std::ios::binary);
	f.write((char*) header, sizeof(header));
	f.write((char*) p.data(), p.size());
}

// One key every four frames, held for two
static bool isDown(int key) {
	static std::vector<int> known;
	size_t i = 0;
	while (i < known.size() && known[i] != key) i++;
	if (i == known.size()) known.push_back(key);
	int t = frame - frames / 2 - 1;
	return t >= 0 && t % 4 < 2 && (t / 4) % known.size() == i;
}

int glfwInit() {
	START();
	if (getenv("FRAMES")) frames = atoi(getenv("FRAMES"));
	return GLFW_TRUE;
}

GLFWwindow *glfwCreateWindow(int w, int h, const char*, GLFWmonitor*, GLFWwindow*) {
	width = w;
	height = h;
	createContext(false);
	createFramebuffer(w, h);
	return (GLFWwindow*) &width;
}

void glfwSwapBuffers(GLFWwindow*) {
	frame++;
	// The ones of the start are known: see image.cpp
	GLenum error = glGetError();
	while (glGetError() != GL_NO_ERROR);
	CHECK(frame == 1 || error == GL_NO_ERROR);
	if (frame == frames / 2) checkImage();
}

int glfwWindowShouldClose(GLFWwindow*) { return frame >= frames; }
double glfwGetTime() { return frame / 60.0; }
int glfwGetKey(GLFWwindow*, int key) { return key != GLFW_KEY_ESCAPE && isDown(key); }
int glfwGetMouseButton(GLFWwindow*, int button) { return isDown(-1 - button); }
void glfwGetCursorPos(GLFWwindow*, double *x, double *y) { *x = width / 2; *y = height / 2; }
void glfwGetFramebufferSize(GLFWwindow*, int *w, int *h) { *w = width; *h = height; }
void glfwGetWindowSize(GLFWwindow*, int *w, int *h) { *w = width; *h = height; }
void glfwWindowHint(int, int) {}
void glfwMakeContextCurrent(GLFWwindow*) {}
void glfwSwapInterval(int) {}
void glfwPollEvents() {}
void glfwSetWindowTitle(GLFWwindow*, const char*) {}

// Every example ends by calling it, after deleting the scene
void glfwTerminate() {
	CHECK(frame == frames);
	PASS();
}
