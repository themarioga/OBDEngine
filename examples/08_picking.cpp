// Select objects and animations with the mouse.
#include "example.h"

int main() {
	Example example("Picking", "Click: select a crate or the animation");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(8, 9, 14), glm::vec3(0, 0, 0));

	// The identifiers may be repeated. With 0, the object cannot be selected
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

	// The animations have no identifier until they get one, and they are touched by the frame that is seen
	std::vector<std::string> files;
	for (int i = 0; i < 24; i++) {
		char name[32];
		snprintf(name, sizeof(name), "data/jump_%02d.obj", i);
		files.push_back(name);
	}
	OBDAnimation *animation = engine->createAnimation(files, "data/jump.mtl", true);
	animation->setPosition(glm::vec3(0, 2, 0));
	animation->setID(6);
	animation->getMaterial()->setDiffuseColor(OBDColor(1, 1, 1));

	// Whatever is selected, to change its color
	auto material = [](OBDSelectable *s) {
		if (OBDAnimation *a = dynamic_cast<OBDAnimation*>(s)) return a->getMaterial();
		return dynamic_cast<OBDObject*>(s)->getMaterial("crate");
	};

	OBDSelectable *selected = nullptr;
	while (example.running()) {
		// Whatever moves, the object or its node, can be selected where it is seen
		for (int i = 0; i < 5; i++) rows[i]->setPosition(glm::vec3(0, 0.6 * std::sin(2 * example.time + i), 0));

		animation->update(1000 * example.delta);

		if (example.clicked()) {
			if (selected) material(selected)->setDiffuseColor(OBDColor(1, 1, 1));

			// Everything in the scene whose box touches the line, starting with the closest one. The scene
			// nodes have the same function, to look only in what hangs from them
			OBDLine line = engine->getRaycastFromScreenCoordinates(example.mouse());
			std::vector<OBDSelectable*> touched = engine->getCollisions(line);
			selected = touched.empty() ? nullptr : touched[0];
			if (selected) {
				material(selected)->setDiffuseColor(OBDColor(0.4, 1, 0.4));
				std::cout << "Selected: " << selected->getID() << std::endl;
			}
		}
		if (selected) selected->rotate(glm::vec3(0, 1, 0), 90 * example.delta);
		example.draw();
	}

	delete animation;
	for (OBDObject *o : objects) delete o;
	for (OBDSceneNode *n : rows) delete n;
	delete light;
}
