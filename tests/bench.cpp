// Usage: bench obj <n> | bench frame <objects> [--gpu] [--no-culling] [--no-sorting] [--overview] [--old] [--group n] [--min n]
// --old: vertex shader without instances. --group: only n copies have the same color.
// --min: copies needed to draw them at once
// --overview: every object is visible, instead of around one fifth of them
// The frame ends with glFinish, so it includes the driver and the renderer.
#include "OBDEngine.h"
#include "ResourceManager/ResourceOBJ.h"

#include <chrono>

#include "gl_context.h"
#include "grid.h"

static double now() {
	return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

int main(int argc, char **argv) {
	if (argc < 3) return 2;
	int n = atoi(argv[2]);

	if (std::string(argv[1]) == "obj") {
		std::string path = "build/grid" + std::to_string(n) + ".obj";
		writeGrid(path, n);
		double start = now();
		ResourceOBJ r;
		r.load(path.c_str());
		printf("OBJ, %d vertices: %.0f ms\n", n * n, now() - start);
		remove(path.c_str());
		return 0;
	}

	bool gpu = false, culling = true, sorting = true, overview = false, old = false;
	int group = 0;
	for (int i = 3; i < argc; i++) {
		if (std::string(argv[i]) == "--gpu") gpu = true;
		if (std::string(argv[i]) == "--no-culling") culling = false;
		if (std::string(argv[i]) == "--no-sorting") sorting = false;
		if (std::string(argv[i]) == "--overview") overview = true;
		if (std::string(argv[i]) == "--old") old = true;
		if (std::string(argv[i]) == "--group") group = atoi(argv[i + 1]);
		if (std::string(argv[i]) == "--min") TEntity::cache.setMinInstances(atoi(argv[i + 1]));
	}
	createContext(gpu);
	createFramebuffer(1280, 720);
	OBDEngine e;
	e.Init(1280, 720);
	e.setFrustumCulling(culling);
	e.setMeshSorting(sorting);
	e.createShaderProgram("default", old ? "data/vertexOld.glsl" : "../shaders/vertexShader.glsl", "../shaders/fragmentShader.glsl");
	e.setCurrentShaderProgram("default");
	OBDCamera *c = e.createCamera(1000, 45);
	c->setCameraPosition(glm::vec3(0, 20, 0));
	c->setTargetPosition(glm::vec3(50, 0, 50));
	e.createLight(OBDColor(1, 1, 1, 1), 1, 0.3, 0.001);
	int side = std::ceil(std::sqrt((double) n));
	if (overview) {
		c->setCameraPosition(glm::vec3(0, 6 * side, 1));
		c->setTargetPosition(glm::vec3(0, 0, 0));
		c->setFarValue(10000);
	}
	for (int i = 0; i < n; i++) {
		OBDObject *o = e.createObject(0, "data/cube.obj", true);
		if (group) for (auto &m : *o->getMaterials()) m.second->getGLSLMaterial()->diffuseColor.r = (i / group) / (float) n;
		o->setPosition(glm::vec3(4 * (i % side - side / 2), 0, 4 * (i / side - side / 2)));
	}

	for (int i = 0; i < 5; i++) e.draw();
	glFinish();
	// CPU: until draw returns. Total: until everything is drawn
	double cpu = 0, start = now();
	int frames = 0;
	while (now() - start < 2000) {
		double t = now();
		e.draw();
		cpu += now() - t;
		glFinish();
		frames++;
	}
	printf("%d meshes: %.2f ms per frame, %.2f of them in draw()\n", 2 * n, (now() - start) / frames, cpu / frames);
}
