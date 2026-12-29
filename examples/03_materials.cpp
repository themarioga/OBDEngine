// Colors, shininess, opacity and the four kinds of texture of a material.
#include "example.h"

int main() {
	Example example("Materials", "SPACE: change the color of the first sphere\nO: make it translucent, or opaque again");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	light->setPosition(glm::vec3(14, 6, 12));
	example.look(glm::vec3(0, 2.5, 14), glm::vec3(0, 0, 0));

	const char *models[] = {
		// Top row: colors
		"data/sphere.obj", "data/sphere.obj", "data/sphere.obj", "data/sphere.obj",
		// Bottom row: diffuse, occlusion, specular and alpha textures
		"data/cube.obj", "data/cube.obj", "data/cube.obj", "data/cube.obj",
	};
	std::vector<OBDObject*> objects;
	for (int i = 0; i < 8; i++) {
		// true: load also the textures that its MTL file names
		OBDObject *o = engine->createObject(1 + i, models[i], true);
		if (i >= 4) o->rotate(glm::vec3(0, 1, 0), 30);
		o->setPosition(glm::vec3(3.4 * (i % 4) - 5.1, i < 4 ? 1.8 : -1.8, 0));
		objects.push_back(o);
	}

	// The materials of an object are found by their name in the MTL file, and can be changed at any time
	OBDMaterial *first = objects[0]->getMaterial("plain");
	first->setDiffuseColor(OBDColor(0.9, 0.3, 0.2));

	// The shininess is the size of the highlight: the higher, the smaller
	OBDMaterial *matte = objects[1]->getMaterial("plain");
	matte->setDiffuseColor(OBDColor(0.3, 0.5, 0.9));
	matte->setSpecularColor(OBDColor(0, 0, 0));
	OBDMaterial *shiny = objects[2]->getMaterial("plain");
	shiny->setDiffuseColor(OBDColor(0.3, 0.5, 0.9));
	shiny->setSpecularColor(OBDColor(1, 1, 1));
	shiny->setSpecularShininess(200);

	// Another material of any MTL file, for a mesh of the object. The mesh has the name of its group in
	// the OBJ file. This material is ours: it can be shared by many objects, and we have to delete it
	OBDMaterial *gold = engine->createMaterial("data/models.mtl", "gold");
	objects[3]->setMaterial("sphere", gold);

	// The first cube has the diffuse texture of its MTL file. The rest get one more.
	// The textures belong to the material from now on: do not delete them
	objects[5]->getMaterial("crate")->setTexture(engine->createTexture(OBDEnums::TEXTURE_OCLUSIONS, "data/occlusion.png"));
	OBDMaterial *specular = objects[6]->getMaterial("crate");
	specular->setTexture(engine->createTexture(OBDEnums::TEXTURE_SPECULAR, "data/specular.png"));
	specular->setSpecularColor(OBDColor(1, 1, 1));
	specular->setSpecularShininess(3);
	// White is transparent. The engine draws these meshes after the opaque ones, from back to front
	objects[7]->getMaterial("crate")->setTexture(engine->createTexture(OBDEnums::TEXTURE_ALPHA, "data/holes.png"));

	bool red = true;
	while (example.running()) {
		if (example.pressed(GLFW_KEY_SPACE)) {
			red = !red;
			first->setDiffuseColor(red ? OBDColor(0.9, 0.3, 0.2) : OBDColor(0.3, 0.8, 0.3));
		}
		// It does not need a texture
		if (example.pressed(GLFW_KEY_O)) first->setOpacity(first->isTransparent() ? 1 : 0.4);
		example.draw();
	}

	for (OBDObject *o : objects) delete o;
	delete gold; // After the objects that use it
	delete light;
}
