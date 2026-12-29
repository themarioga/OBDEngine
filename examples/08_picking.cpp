// Select objects with the mouse.
#include "example.h"

int main() {
	Example example("Picking", "Click: select a crate");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(8, 9, 14), glm::vec3(0, 0, 0));

	// The identifiers must be unique inside each scene node. With 0, the object cannot be selected
	std::vector<OBDSceneNode*> rows;
	std::vector<OBDObject*> objects;
	for (int z = -2; z <= 2; z++) {
		OBDSceneNode *row = engine->createSceneNode();
		for (int x = -2; x <= 2; x++) {
			OBDObject *o = engine->createObject(row, x + 3, "data/cube.obj", true);
			o->setPosition(glm::vec3(3 * x, 0, 3 * z));
			objects.push_back(o);
		}
		rows.push_back(row);
	}

	OBDObject *selected = nullptr;
	while (example.running()) {
		// Whatever moves, the object or its node, can be selected where it is seen
		for (int i = 0; i < 5; i++) rows[i]->setPosition(glm::vec3(0, 0.6 * std::sin(2 * example.time + i), 0));

		if (example.clicked()) {
			if (selected) selected->getMaterial("crate")->setDiffuseColor(OBDColor(1, 1, 1));

			// Every object below the node whose box touches the line, starting with the closest one.
			// getCollisionID gives only the identifiers of one node, without order
			OBDLine line = engine->getRaycastFromScreenCoordinates(example.mouse());
			std::vector<OBDObject*> touched = engine->getDefaultLayer()->getCollisions(line);
			selected = touched.empty() ? nullptr : touched[0];
			if (selected) {
				selected->getMaterial("crate")->setDiffuseColor(OBDColor(0.4, 1, 0.4));
				std::cout << "Selected: " << selected->getID() << std::endl;
			}
		}
		if (selected) selected->rotate(glm::vec3(0, 1, 0), 90 * example.delta);
		example.draw();
	}

	for (OBDObject *o : objects) delete o;
	for (OBDSceneNode *n : rows) delete n;
	delete light;
}
