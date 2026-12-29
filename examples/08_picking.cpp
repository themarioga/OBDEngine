// Select objects with the mouse.
#include "example.h"

// Distance along the line, from 0 to 1, at which it enters the box. More than 1 if it does not touch it
static f32 distanceToBox(OBDLine line, aabb::AABB box) {
	f32 enter = 0, leave = 1;
	for (int i = 0; i < 3; i++) {
		f32 direction = line.end[i] - line.start[i];
		if (direction == 0) direction = 1e-9;
		f32 a = (box.lowerBound[i] - line.start[i]) / direction, b = (box.upperBound[i] - line.start[i]) / direction;
		enter = std::max(enter, std::min(a, b));
		leave = std::min(leave, std::max(a, b));
	}
	return enter <= leave ? enter : 2;
}

int main() {
	Example example("Picking", "Click: select a crate");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(8, 9, 14), glm::vec3(0, 0, 0));

	// The identifiers must be unique inside each scene node. With 0, the object cannot be selected
	std::map<u32, OBDObject*> objects;
	for (int x = -2; x <= 2; x++) for (int z = -2; z <= 2; z++) {
		u32 id = objects.size() + 1;
		OBDObject *o = engine->createObject(id, "data/cube.obj", true);
		o->setPosition(glm::vec3(3 * x, 0, 3 * z));
		// The box used to select it does not follow the object: update it each time it moves. It takes
		// into account the position and the scale of the object, but not its rotation or its scene node
		o->refreshModelMatrix(glm::mat4(1));
		o->refreshBoundingBox();
		objects[id] = o;
	}

	OBDObject *selected = nullptr;
	while (example.running()) {
		if (example.clicked()) {
			if (selected) selected->getMaterial("crate")->setDiffuseColor(OBDColor(1, 1, 1));
			selected = nullptr;

			// Every object whose box may touch the line, without any order: look for the closest one
			OBDLine line = engine->getRaycastFromScreenCoordinates(example.mouse());
			f32 closest = 1;
			for (u32 id : engine->getDefaultLayer()->getCollisionID(line)) {
				f32 distance = distanceToBox(line, objects[id]->getBoundingBox());
				if (distance <= closest) {
					closest = distance;
					selected = objects[id];
				}
			}
			if (selected) {
				selected->getMaterial("crate")->setDiffuseColor(OBDColor(0.4, 1, 0.4));
				std::cout << "Selected: " << selected->getID() << std::endl;
			}
		}
		if (selected) selected->rotate(glm::vec3(0, 1, 0), 90 * example.delta);
		example.draw();
	}

	for (auto &o : objects) delete o.second;
	delete light;
}
