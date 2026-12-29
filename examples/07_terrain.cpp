// A terrain made from a grey image, an object that walks on it and the point under the mouse.
#include "example.h"

int main() {
	Example example("Terrain", "Click: put a crate on the ground");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	light->setPosition(glm::vec3(60, 60, 60));
	example.look(glm::vec3(48, 32, 80), glm::vec3(32, 0, 29));

	// One vertex per pixel and unit, from (0, 0) to (width - 1, height - 1). The height of each one is
	// (pixel from -1 to 1 + offset) * scale. The last value is the step between pixels:
	// with 2, only one of every two is used.
	// getY and getRayCollision expect the terrain at the origin; if you move it, call afterwards
	// terrain->refreshModelMatrix(glm::mat4(1))
	OBDTerrain *terrain = engine->createTerrain("data/height.png", 1, 6, 1);
	terrain->setTexture(engine->createTexture(OBDEnums::TEXTURE_DIFFUSE, "data/ground.png"));
	terrain->getTerrainMesh()->getMaterial()->setSpecularColor(OBDColor(0, 0, 0));

	OBDObject *walker = engine->createObject(1, "data/sphere.obj", true);
	walker->getMaterial("plain")->setDiffuseColor(OBDColor(0.9, 0.2, 0.2));

	std::vector<OBDObject*> crates;
	while (example.running()) {
		f32 x = 32 + 18 * std::cos(0.4 * example.time), z = 32 + 18 * std::sin(0.4 * example.time);
		walker->setPosition(glm::vec3(x, terrain->getY(x, z) + 1, z));

		if (example.clicked()) {
			OBDLine ray = engine->getRaycastFromScreenCoordinates(example.mouse());
			glm::vec3 point = terrain->getRayCollision(ray);
			if (point != glm::vec3(0)) { // The ray does not touch the terrain
				OBDObject *crate = engine->createObject(2 + crates.size(), "data/cube.obj", true);
				crate->setPosition(point + glm::vec3(0, 1, 0));
				crates.push_back(crate);
			}
		}
		example.draw();
	}

	for (OBDObject *o : crates) delete o;
	delete walker;
	delete terrain;
	delete light;
}
