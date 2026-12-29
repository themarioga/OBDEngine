// Point and directional lights. The default shader accepts up to 10 (MAX_LIGHTS) and adds them all.
//
// The default shader measures the position of the lights from the camera, not from the origin of the
// world: x to its right, y up and -z forward. A light at (0, 0, 0) is like a torch in its hand.
// 12_shaders.cpp has a shader that uses the coordinates of the world.
#include "example.h"

int main() {
	Example example("Lights", "1, 2, 3: red, green and blue point lights\n4: white directional light");
	OBDEngine *engine = example.engine;
	example.look(glm::vec3(0, 6, 12), glm::vec3(0, 0, 0));

	std::vector<OBDLight*> lights;
	// Color, intensity, ambient (light that reaches every side) and attenuation (how fast it fades
	// with the square of the distance; with 0 it does not)
	lights.push_back(engine->createLight(OBDColor(1, 0.2, 0.2), 1, 0.05, 0.02));
	lights.push_back(engine->createLight(OBDColor(0.2, 1, 0.2), 1, 0.05, 0.02));
	lights.push_back(engine->createLight(OBDColor(0.3, 0.3, 1), 1, 0.05, 0.02));

	// The position of a directional light is the direction in which it shines
	OBDLight *sun = engine->createLight(OBDColor(1, 1, 1), 0.4, 0.1, 0);
	sun->setType(OBDEnums::LIGHT_DIRECTIONAL);
	sun->setPosition(glm::vec3(-1, -1, -1));
	lights.push_back(sun);

	std::vector<OBDObject*> objects;
	for (int x = -2; x <= 2; x++) for (int z = -2; z <= 2; z++) {
		OBDObject *o = engine->createObject(objects.size() + 1, "data/sphere.obj", true);
		o->setPosition(glm::vec3(2.6 * x, 0, 2.6 * z));
		objects.push_back(o);
	}

	while (example.running()) {
		// In circles in front of the camera, between it and the spheres
		for (int i = 0; i < 3; i++) {
			f32 angle = example.time + glm::radians(120.0f * i);
			lights[i]->setPosition(glm::vec3(6 * std::cos(angle), 3 + 3 * std::sin(angle), -9));
		}
		for (int i = 0; i < 4; i++) {
			if (example.pressed(GLFW_KEY_1 + i)) lights[i]->setActive(!lights[i]->getActive());
		}
		example.draw();
	}

	for (OBDObject *o : objects) delete o;
	for (OBDLight *l : lights) delete l;
}
