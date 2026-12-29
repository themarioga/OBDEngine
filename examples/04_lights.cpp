// Point, directional and spot lights. The default shader accepts up to 10 (MAX_LIGHTS) and adds them all.
#include "example.h"

int main() {
	Example example("Lights", "1, 2, 3: red, green and blue point lights\n4: white directional light\n5: spot");
	OBDEngine *engine = example.engine;
	example.look(glm::vec3(0, 6, 12), glm::vec3(0, 0, 0));

	std::vector<OBDLight*> lights;
	// Color, intensity, ambient (light that reaches every side) and attenuation (how fast it fades
	// with the square of the distance; with 0 it does not)
	lights.push_back(engine->createLight(OBDColor(1, 0.2, 0.2), 1, 0.05, 0.02));
	lights.push_back(engine->createLight(OBDColor(0.2, 1, 0.2), 1, 0.05, 0.02));
	lights.push_back(engine->createLight(OBDColor(0.3, 0.3, 1), 1, 0.05, 0.02));

	// The position of a directional light is the direction in which it shines. It has no attenuation
	OBDLight *sun = engine->createLight(OBDColor(1, 1, 1), 0.4, 0.1, 0);
	sun->setType(OBDEnums::LIGHT_DIRECTIONAL);
	sun->setPosition(glm::vec3(-1, -1, -1));
	lights.push_back(sun);

	// A spot is a point light that only shines inside a cone: where it looks, the angle from its center to
	// where the light ends, and the one where it starts to fade
	OBDLight *spot = engine->createLight(OBDColor(1, 0.9, 0.6), 1.5, 0, 0);
	spot->setType(OBDEnums::LIGHT_SPOT);
	spot->setPosition(glm::vec3(0, 8, 0));
	spot->setAngle(14, 9);
	lights.push_back(spot);

	std::vector<OBDObject*> objects;
	for (int x = -2; x <= 2; x++) for (int z = -2; z <= 2; z++) {
		OBDObject *o = engine->createObject(objects.size() + 1, "data/sphere.obj", true);
		o->setPosition(glm::vec3(2.6 * x, 0, 2.6 * z));
		objects.push_back(o);
	}

	while (example.running()) {
		// In circles over the spheres
		for (int i = 0; i < 3; i++) {
			f32 angle = example.time + glm::radians(120.0f * i);
			lights[i]->setPosition(glm::vec3(5 * std::cos(angle), 3, 5 * std::sin(angle)));
		}
		spot->setDirection(glm::vec3(4 * std::sin(0.7 * example.time), -8, 4 * std::sin(0.9 * example.time)));
		for (int i = 0; i < 5; i++) {
			if (example.pressed(GLFW_KEY_1 + i)) lights[i]->setActive(!lights[i]->getActive());
		}
		example.draw();
	}

	for (OBDObject *o : objects) delete o;
	for (OBDLight *l : lights) delete l;
}
