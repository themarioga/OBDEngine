// OpenGL 3.3 core context without a window, through EGL. EGL is declared here because its headers
// are not a dependency of the engine.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifndef MESA_EGL_VENDOR
#define MESA_EGL_VENDOR "/usr/share/glvnd/egl_vendor.d/50_mesa.json"
#endif

extern "C" {
	void *eglGetProcAddress(const char*);
	unsigned eglInitialize(void*, int*, int*);
	unsigned eglBindAPI(unsigned);
	void *eglCreateContext(void*, void*, void*, const int*);
	unsigned eglMakeCurrent(void*, void*, void*, void*);
}

// gpu: use the first device that works instead of the software renderer of Mesa
static void createContext(bool gpu) {
	if (!gpu) {
		// Before the first call to EGL, which is when it chooses the drivers
		setenv("LIBGL_ALWAYS_SOFTWARE", "1", 1);
		setenv("__EGL_VENDOR_LIBRARY_FILENAMES", MESA_EGL_VENDOR, 0);
	}
	typedef void *(*GetDisplay)(unsigned, void*, const int*);
	typedef unsigned (*QueryDevices)(int, void**, int*);
	GetDisplay getDisplay = (GetDisplay) eglGetProcAddress("eglGetPlatformDisplayEXT");
	QueryDevices queryDevices = (QueryDevices) eglGetProcAddress("eglQueryDevicesEXT");

	void *devices[16] = {nullptr};
	int n = 1;
	if (gpu && (!queryDevices || !queryDevices(16, devices, &n))) n = 0;

	for (int i = 0; i < n && getDisplay; i++) {
		void *display = gpu ? getDisplay(0x313F, devices[i], nullptr) : getDisplay(0x31DD, nullptr, nullptr);
		if (!display || !eglInitialize(display, nullptr, nullptr) || !eglBindAPI(0x30A2)) continue;
		const int attributes[] = {0x3098, 3, 0x30FB, 3, 0x30FD, 1, 0x3038};
		void *context = eglCreateContext(display, nullptr, nullptr, attributes);
		if (!context || !eglMakeCurrent(display, nullptr, nullptr, context)) continue;
		const char *renderer = (const char*) glGetString(GL_RENDERER);
		printf("OpenGL: %s\n", renderer);
		// The reference images are only valid for the software renderer
		if (gpu || strstr(renderer, "llvmpipe")) return;
	}
	printf("Could not create an OpenGL 3.3 context\n");
	exit(1);
}

static void createFramebuffer(int w, int h) {
	GLuint fbo, buffers[2];
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glGenRenderbuffers(2, buffers);
	glBindRenderbuffer(GL_RENDERBUFFER, buffers[0]);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, buffers[0]);
	glBindRenderbuffer(GL_RENDERBUFFER, buffers[1]);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, buffers[1]);
	glViewport(0, 0, w, h);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		printf("Incomplete framebuffer\n");
		exit(1);
	}
}
