// Load files with the resource manager: a scene described in JSON, and a big model without stopping
// the application. Each file is only read once, and is freed with the engine or when it is asked for.
#include "example.h"

#include "ResourceManager/ResourceJSON.h"

#define BIG_MODEL "build/big.obj"

// A surface of n x n vertices
static void writeBigModel(int n) {
	std::ofstream f(BIG_MODEL);
	f << "mtllib ../data/models.mtl\no big\n";
	for (int z = 0; z < n; z++) for (int x = 0; x < n; x++) {
		f32 u = x / (n - 1.0), v = z / (n - 1.0);
		f << "v " << 16 * u - 8 << " " << 0.5 * std::sin(12 * u) * std::cos(9 * v) << " " << 8 * v - 4 << "\nvt " << u << " " << v << "\n";
	}
	f << "vn 0 1 0\nusemtl gold\n";
	for (int z = 0; z < n - 1; z++) for (int x = 0; x < n - 1; x++) {
		int a = z * n + x + 1, b = a + 1, c = a + n, d = c + 1;
		f << "f " << a << "/" << a << "/1 " << c << "/" << c << "/1 " << b << "/" << b << "/1\n";
		f << "f " << b << "/" << b << "/1 " << c << "/" << c << "/1 " << d << "/" << d << "/1\n";
	}
}

int main() {
	Example example("Resources", "SPACE: free the big model, or load it again");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(0, 6, 13), glm::vec3(0, -0.5, 0));

	// true: wait until it is loaded
	ResourceManager *resources = engine->getResourceManager();

	// What cannot be loaded throws an OBDError. If nobody catches it, the program ends. Without waiting, it is
	// engine->draw() that throws it
	try {
		engine->createObject(50, "data/missing.obj", true);
	} catch (OBDError &e) {
		std::cout << "Going on without it: " << e.what() << std::endl;
	}

	json &scene = *((ResourceJSON*) resources->getResource("data/scene.json", true))->getJSON();
	std::vector<OBDObject*> objects;
	for (json &o : scene["objects"]) {
		OBDObject *object = engine->createObject(objects.size() + 1, o["model"].get<std::string>(), false);
		// Load its textures in another thread. Until they arrive it is drawn only with its colors
		ResourceMTL *materials = (ResourceMTL*) resources->getResource("data/models.mtl", true);
		engine->loadObjectTexturesFromMTL(object, materials, false);
		f32 scale = o["scale"].get<f32>();
		std::vector<f32> p = o["position"].get<std::vector<f32>>();
		object->setScale(glm::vec3(scale));
		object->setPosition(glm::vec3(p[0], p[1], p[2]));
		objects.push_back(object);
	}

	// false: load it in another thread. engine->draw() starts the pending loads
	std::cout << "Loading " BIG_MODEL "..." << std::endl;
	writeBigModel(300);
	resources->loadResource(BIG_MODEL, false);

	OBDObject *big = nullptr;
	bool loading = true;
	while (example.running()) {
		// The scene keeps moving in the meantime
		for (OBDObject *o : objects) o->rotate(glm::vec3(0, 1, 0), 60 * example.delta);

		// nullptr until it is ready. getResource would ask for it if it was not loading
		if (loading && resources->getLoadedResource(BIG_MODEL) != nullptr) {
			loading = false;
			std::cout << "Loaded after " << example.time << " s" << std::endl;
			// Already in memory. The objects have to be created in the main thread
			big = engine->createObject(100, BIG_MODEL, true);
			big->setPosition(glm::vec3(0, -2, 0));
		}

		if (example.pressed(GLFW_KEY_SPACE) && !loading) {
			if (big != nullptr) {
				// Deleting the object does not free its files: other objects may need them later.
				// releaseUnusedResources() frees at once all the ones that nothing uses
				delete big;
				big = nullptr;
				resources->releaseResource(BIG_MODEL);
			} else {
				resources->loadResource(BIG_MODEL, false);
				loading = true;
			}
		}
		example.draw();
	}

	delete big;
	for (OBDObject *o : objects) delete o;
	delete light;
}
