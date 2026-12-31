// Draws reference scenes with the real shaders and compares them with reference/*.tga.
// Usage: image --list | image <scene>[:old|:plain|:hand] [--update]. Must be run from the folder tests/.
#include "OBDEngine.h"
#include <stb_image/stb_image.h>

#include "check.h"
#include "gl_context.h"

#define W 200
#define H 150
// Other versions of Mesa may round differently: some pixels of the edges can change
#define TOLERANCE 2
#define MAX_DIFFERENT_PIXELS (W * H / 500)

#define SHADERS "../shaders/"

typedef std::vector<unsigned char> Pixels;

// Vertex shader of the default program, and the one of the scene mixed for its own node
static std::string vertexShader = SHADERS "vertexShader.glsl", ownVertexShader = "data/vertexOld.glsl";

// Whether the billboards, images, skyboxes and particles hang from nodes without their shader
static bool plainNodes = false;

static OBDEngine *engine;
static OBDCamera *camera;

static OBDObject *object(OBDSceneNode *parent, std::string path, glm::vec3 position, glm::vec3 rotation = glm::vec3(0), glm::vec3 scale = glm::vec3(1)) {
	static u32 id = 0;
	OBDObject *o = engine->createObject(parent, ++id, path, true);
	o->setPosition(position);
	o->setRotation(rotation);
	o->setScale(scale);
	return o;
}

static OBDObject *object(std::string path, glm::vec3 position, glm::vec3 rotation = glm::vec3(0), glm::vec3 scale = glm::vec3(1)) {
	return object(engine->getDefaultLayer(), path, position, rotation, scale);
}

static OBDLight *light(OBDColor color, f32 intensity, glm::vec3 position) {
	OBDLight *l = engine->createLight(color, intensity, 0.3, 0.001);
	l->setPosition(position);
	return l;
}

static void look(glm::vec3 from, glm::vec3 to) {
	camera->setCameraPosition(from);
	camera->setTargetPosition(to);
}

// Node for the entities that have their own program
static OBDSceneNode *nodeWith(std::string name, std::string vertex, std::string fragment) {
	if (!plainNodes) return engine->createShaderedSceneNode(name, vertex, fragment);
	engine->createShaderProgram(name, vertex, fragment);
	return engine->createSceneNode();
}

static OBDParticleSystem *particlesIn(OBDSceneNode *node, glm::vec3 position) {
	if (!plainNodes) return engine->createParticleSystem(node, position);
	return engine->createParticleSystem(node, engine->getRegisteredShaderProgram("particles"), position);
}

// ---- Scenes ----------------------------------------------------------------------------------------

static void transforms() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	object("data/cube.obj", glm::vec3(-3, 0, 0), glm::vec3(30, 40, 0));
	object("data/cube.obj", glm::vec3(0, 0, 0), glm::vec3(0, 60, 20), glm::vec3(1.5, 0.5, 1));
	object("data/cube.obj", glm::vec3(3, 1, -2), glm::vec3(0, 200, 0), glm::vec3(0.7));
	look(glm::vec3(0, 3, 9), glm::vec3(0, 0, 0));
}

static void hierarchy() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	OBDSceneNode *a = engine->createSceneNode();
	a->rotate(glm::vec3(0, 1, 0), 30);
	a->translate(glm::vec3(1, 0, 0));
	OBDSceneNode *b = engine->createSceneNode(a);
	b->translate(glm::vec3(0, 1, 0));
	b->scale(glm::vec3(0.6));
	object(a, "data/cube.obj", glm::vec3(-2, 0, 0));
	object(b, "data/cube.obj", glm::vec3(2, 0, 0), glm::vec3(45, 0, 0));
	OBDObject *o = object(b, "data/cube.obj", glm::vec3(0, 2, 0));
	o->getMeshes()->begin()->second->translate(glm::vec3(1, 0, 0));
	look(glm::vec3(2, 4, 9), glm::vec3(0, 0, 0));
}

static void terrain() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(10, 30, 45));
	OBDTerrain *t = engine->createTerrain("data/height.png", 0, 3, 1);
	t->setTexture(engine->createTexture(OBDEnums::TextureTypes::TEXTURE_DIFFUSE, "data/checker.png"));
	object("data/cube.obj", glm::vec3(16, 5, 16));
	look(glm::vec3(16, 14, 42), glm::vec3(16, 0, 14));
}

// Glass before and after the opaque objects behind it
static void transparency() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	object("data/cube.obj", glm::vec3(-2, 0, -4));
	object("data/glass.obj", glm::vec3(-2, 0, 0), glm::vec3(0, 30, 0));
	object("data/glass.obj", glm::vec3(2, 0, 0), glm::vec3(0, 30, 0));
	object("data/cube.obj", glm::vec3(2, 0, -4));
	look(glm::vec3(0, 2, 9), glm::vec3(0, 0, 0));
}

static std::vector<OBDLight*> sceneLights;

static void lights() {
	sceneLights.push_back(light(OBDColor(1, 0.2, 0.2, 1), 1, glm::vec3(5, 0, 0)));
	sceneLights.push_back(light(OBDColor(0.2, 1, 0.2, 1), 1, glm::vec3(-5, 0, 0)));
	sceneLights.push_back(light(OBDColor(0.2, 0.2, 1, 1), 1, glm::vec3(0, 5, 0)));
	object("data/cube.obj", glm::vec3(0, 0, 0), glm::vec3(20, 30, 0), glm::vec3(2));
	look(glm::vec3(0, 3, 9), glm::vec3(0, 0, 0));
}

// Every kind of entity, with meshes before, inside and after a node with its own shader
static void mixed() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	object("data/cube.obj", glm::vec3(-3, 0, 0), glm::vec3(0, 30, 0));

	OBDSceneNode *middle = engine->createSceneNode();
	OBDSceneNode *own = engine->createShaderedSceneNode(middle, "own", ownVertexShader, SHADERS "fragmentShader.glsl");
	object(own, "data/cube.obj", glm::vec3(0, 0, -2), glm::vec3(0, 45, 0));
	object("data/glass.obj", glm::vec3(2, 0, 2), glm::vec3(0, 10, 0));
	object("data/cube.obj", glm::vec3(3, 0, -1), glm::vec3(0, 60, 0));

	OBDSceneNode *sky = nodeWith("sky", SHADERS "vertexShaderSkybox.glsl", SHADERS "fragmentShaderSkybox.glsl");
	engine->createSkybox(sky, engine->getRegisteredShaderProgram("sky"), std::vector<std::string>(6, "data/sky.png"));
	OBDSceneNode *bars = nodeWith("bars", SHADERS "vertexShaderBillboards.glsl", SHADERS "fragmentShaderBillboards.glsl");
	OBDBillboard *bar = engine->createBillboard(bars, engine->getRegisteredShaderProgram("bars"), glm::vec3(-3, 2, 0), glm::vec2(2, 0.3));
	bar->setColor(OBDColor(0.2, 0.2, 0.2, 1));
	OBDSceneNode *hud = nodeWith("hud", SHADERS "vertexShaderImageVideo.glsl", SHADERS "fragmentShaderImageVideo.glsl");
	engine->createImage(hud, engine->getRegisteredShaderProgram("hud"), "data/checker.png")->setPosition(glm::vec3(4, 3, -0.5));
	look(glm::vec3(0, 3, 9), glm::vec3(0, 0, 0));
}

// Whether the positions of the scenes "attached" and "aura" are the ones in the world instead of following a node
static bool byHand = false;

// A billboard, a lamp and a spot in a node that is moved, turned and scaled, and a sun with a direction
static void attached() {
	OBDSceneNode *outer = engine->createSceneNode(), *node = engine->createSceneNode(outer);
	OBDSceneNode *place = byHand ? engine->getDefaultLayer() : node;
	engine->createShaderProgram("bars", SHADERS "vertexShaderBillboards.glsl", SHADERS "fragmentShaderBillboards.glsl");
	OBDBillboard *bar = engine->createBillboard(place, engine->getRegisteredShaderProgram("bars"), glm::vec3(0), glm::vec2(2, 0.4));
	bar->setColor(OBDColor(0.6, 0.1, 0.1, 0.5));
	bar->setFrontColor(OBDColor(0.2, 0.9, 0.2, 1));
	bar->setFrontWidth(0.5);
	OBDLight *lamp = byHand ? engine->createLight(OBDColor(1, 0.6, 0.2), 1, 0.05, 0.05) : engine->createLight(node, OBDColor(1, 0.6, 0.2), 1, 0.05, 0.05);
	OBDLight *spot = byHand ? engine->createLight(OBDColor(0.3, 0.5, 1), 2, 0, 0) : engine->createLight(node, OBDColor(0.3, 0.5, 1), 2, 0, 0);
	spot->setType(OBDEnums::LIGHT_SPOT);
	OBDLight *sun = engine->createLight(OBDColor(1, 1, 1), 0.3, 0.2, 0);
	sun->setType(OBDEnums::LIGHT_DIRECTIONAL);
	if (byHand) sun->setPosition(glm::vec3(-1, -2, -1));
	else sun->setDirection(glm::vec3(-1, -2, -1));
	object("data/cube.obj", glm::vec3(0, -1, 0), glm::vec3(0), glm::vec3(5, 0.2, 4));
	object("data/glass.obj", glm::vec3(-1.5, 0.5, 2));

	// After creating them, so they follow it
	outer->setPosition(glm::vec3(-2, 1, 0));
	outer->setRotation(glm::vec3(0, 40, 0));
	node->setPosition(glm::vec3(1, 0, 0.5));
	node->setRotation(glm::vec3(0, 0, 20));
	node->setScale(glm::vec3(1.5));
	const glm::vec3 up(0, 1, 0), side(1.5, 0.5, 0), direction(1, -1, 0.3);
	const glm::mat4 world = byHand ? node->getWorldMatrix() : glm::mat4(1);
	bar->setPosition(glm::vec3(world * glm::vec4(up, 1)));
	lamp->setPosition(glm::vec3(world * glm::vec4(side, 1)));
	spot->setPosition(glm::vec3(world * glm::vec4(up, 1)));
	spot->setDirection(glm::mat3(world) * direction);
	look(glm::vec3(0, 5, 9), glm::vec3(0, 0, 0));
}

// Particles that follow a node, behind and in front of a glass, or left where they should be
static void aura() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	engine->createShaderProgram("particles", SHADERS "vertexShaderParticles.glsl", SHADERS "fragmentShaderParticles.glsl");
	OBDSceneNode *node = engine->createSceneNode();
	OBDParticleSystem *p = engine->createParticleSystem(node, engine->getRegisteredShaderProgram("particles"), glm::vec3(0, 0.5, 0));
	p->setFollow(true);
	p->createEmiter(glm::vec3(1.5, 0, 0), 30, OBDColor(1, 0.6, 0.1, 0.8), 2000, 40, glm::vec2(0.5, 0.5));
	p->addAffector(new OBDRotateAffector(glm::vec3(0), glm::vec3(0, 150, 0)));
	for (int i = 0; i < 100; i++) p->update(20);
	object("data/glass.obj", glm::vec3(1.5, 0, 0));
	object("data/cube.obj", glm::vec3(-3, 0, -2));

	node->setPosition(glm::vec3(1.5, 0, 0));
	node->setRotation(glm::vec3(0, 0, 25));
	node->setScale(glm::vec3(1.3, 1, 1.3));
	// The same place in the world, that does not follow it any more
	if (byHand) {
		p->setFollow(false);
		node->setPosition(glm::vec3(-5, 3, 0));
	}
	look(glm::vec3(0, 3, 9), glm::vec3(0, 0, 0));
}

static void orthographic() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	object("data/cube.obj", glm::vec3(-2, 0, 0), glm::vec3(0, 30, 0));
	object("data/cube.obj", glm::vec3(3.5, 0, -5), glm::vec3(0, 30, 0));
	camera->setParallelProjection();
	TCamera *c = camera->getCameraEntity();
	c->setLeft(-4);
	c->setRight(4);
	c->setBottom(-3);
	c->setTop(3);
	look(glm::vec3(3, 4, 9), glm::vec3(0, 0, 0));
}

// Behind and in front of a cube, and also where they cannot be drawn
static void particles() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	object("data/cube.obj", glm::vec3(0, 0, 0), glm::vec3(0, 30, 0));
	OBDSceneNode *own = nodeWith("particles", SHADERS "vertexShaderParticles.glsl", SHADERS "fragmentShaderParticles.glsl");
	for (OBDSceneNode *node : {own, engine->getDefaultLayer()}) {
		OBDParticleSystem *p = node == own ? particlesIn(node, glm::vec3(-4, 0, -4)) : engine->createParticleSystem(node, glm::vec3(-4, 0, -4));
		p->createEmiter(glm::vec3(4, 2, 4), 20, OBDColor(1, 0.6, 0.1, 1), 2000, 10, glm::vec2(0.8, 0.8));
		p->addAffector(new OBDGravityAffector(glm::vec3(0, -2, 0)));
		p->addAffector(new OBDFadeOutAffector(1000, OBDColor(1, 0, 0, 0)));
		for (int i = 0; i < 100; i++) p->update(20);
	}
	look(glm::vec3(0, 3, 9), glm::vec3(0, 0, 0));
}

// A floor with a wide and soft spot, a narrow and hard one that is not vertical, and one that looks away
static void spots() {
	object("data/cube.obj", glm::vec3(0, -1, 0), glm::vec3(0), glm::vec3(8, 0.5, 6));
	object("data/cube.obj", glm::vec3(-2, 0.5, 0), glm::vec3(0, 30, 0));
	OBDLight *wide = light(OBDColor(1, 1, 1, 1), 1, glm::vec3(-2, 6, 0));
	wide->setAngle(35, 10);
	OBDLight *narrow = light(OBDColor(1, 0.8, 0.2, 1), 1, glm::vec3(6, 5, 0));
	narrow->setDirection(glm::vec3(-3, -5, 1));
	narrow->setAngle(12, 12);
	OBDLight *away = light(OBDColor(0, 0, 1, 1), 1, glm::vec3(0, 4, 4));
	away->setDirection(glm::vec3(0, 1, 0));
	for (OBDLight *l : {wide, narrow, away}) l->setType(OBDEnums::LIGHT_SPOT);
	look(glm::vec3(0, 8, 11), glm::vec3(0, 0, 0));
}

// Transparent objects one in front of the other. The first ones that are created are the nearest
static void glasses() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	OBDColor colors[] = {OBDColor(1, 0.2, 0.2, 1), OBDColor(0.2, 1, 0.2, 1), OBDColor(0.3, 0.3, 1, 1)};
	for (int i = 0; i < 3; i++) {
		object("data/glass.obj", glm::vec3(1.2 * i - 2.5, 0.5 * i, 3 - 3 * i))->getMaterial("glass")->setDiffuseColor(colors[i]);
	}
	// Copies, that are drawn at once
	for (int i = 0; i < 5; i++) object("data/glass.obj", glm::vec3(2 + 0.4 * i, 0.4 * i, 3 - 2.5 * i));
	object("data/cube.obj", glm::vec3(0, 0, -9), glm::vec3(0), glm::vec3(6, 1, 1));
	look(glm::vec3(0, 2, 10), glm::vec3(0, 0, 0));
}

// Behind the glass: another one with its own shader, a bar, fire on both sides and the sky
static void behindGlass() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	object("data/glass.obj", glm::vec3(0, 0, 3), glm::vec3(0), glm::vec3(3, 1.5, 0.1));
	OBDSceneNode *own = engine->createShaderedSceneNode("own", ownVertexShader, SHADERS "fragmentShader.glsl");
	object(own, "data/glass.obj", glm::vec3(-2, 0, -2), glm::vec3(0, 45, 0))->getMaterial("glass")->setDiffuseColor(OBDColor(1, 0.3, 0.3, 1));
	OBDSceneNode *sky = nodeWith("sky", SHADERS "vertexShaderSkybox.glsl", SHADERS "fragmentShaderSkybox.glsl");
	engine->createSkybox(sky, engine->getRegisteredShaderProgram("sky"), std::vector<std::string>(6, "data/sky.png"));
	OBDSceneNode *bars = nodeWith("bars", SHADERS "vertexShaderBillboards.glsl", SHADERS "fragmentShaderBillboards.glsl");
	OBDBillboard *bar = engine->createBillboard(bars, engine->getRegisteredShaderProgram("bars"), glm::vec3(0, 1, 0), glm::vec2(2, 0.4));
	bar->setColor(OBDColor(0.2, 0.2, 0.2, 1));
	bar->setFrontWidth(0.6);
	OBDSceneNode *fire = nodeWith("particles", SHADERS "vertexShaderParticles.glsl", SHADERS "fragmentShaderParticles.glsl");
	OBDParticleSystem *p = particlesIn(fire, glm::vec3(3, 0, -4));
	p->createEmiter(glm::vec3(-1.5, 0, 5), 20, OBDColor(1, 0.6, 0.1, 1), 2000, 1, glm::vec2(0.6, 0.6));
	for (int i = 0; i < 100; i++) p->update(20);
	look(glm::vec3(0, 2, 10), glm::vec3(0, 0, 0));
}

// Without alpha textures: half transparent cubes, a copy of them with another program, one with an alpha
// texture too, and one that cannot be seen. The first ones are the nearest
static void opacity() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	OBDSceneNode *own = engine->createShaderedSceneNode("own", ownVertexShader, SHADERS "fragmentShader.glsl");
	for (int i = 0; i < 4; i++) {
		OBDObject *o = object(i % 2 ? own : engine->getDefaultLayer(), "data/cube.obj", glm::vec3(1.5 * i - 3, 0.3 * i, 3 - 2.5 * i), glm::vec3(0, 20, 0));
		for (auto &m : *o->getMaterials()) m.second->setOpacity(0.5);
	}
	object("data/glass.obj", glm::vec3(3.5, -1, 2))->getMaterial("glass")->setOpacity(0.4);
	OBDObject *invisible = object("data/cube.obj", glm::vec3(0, 0, 5));
	for (auto &m : *invisible->getMaterials()) m.second->setOpacity(0);
	object("data/cube.obj", glm::vec3(0, 0, -9), glm::vec3(0), glm::vec3(6, 0.5, 1));
	look(glm::vec3(0, 3, 10), glm::vec3(0, 0, 0));
}

// The same cube with other materials
static void cubeWith(std::string mtl, glm::vec3 position) {
	OBDObject *o = object("data/cube.obj", position, glm::vec3(20, 30, 0));
	o->setMaterials((ResourceMTL*) engine->getResourceManager()->getResource(mtl, true));
}

// Three cubes: with every value, with a black Ka, that only loses the ambient light, and without Ka nor Kd
static void ambient() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	cubeWith("data/cube.mtl", glm::vec3(-3, 0, 0));
	cubeWith("data/black.mtl", glm::vec3(0, 0, 0));
	cubeWith("data/unset.mtl", glm::vec3(3, 0, 0));
	look(glm::vec3(0, 2, 9), glm::vec3(0, 0, 0));
}

// Half transparent because of their file, and one of the materials with an alpha texture too
static void dissolve() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	cubeWith("data/dissolve.mtl", glm::vec3(-1.5, 0, 1));
	cubeWith("data/dissolve.mtl", glm::vec3(1.5, 0, 0));
	object("data/cube.obj", glm::vec3(0, 0, -5), glm::vec3(0), glm::vec3(6, 0.5, 1));
	look(glm::vec3(0, 2, 9), glm::vec3(0, 0, 0));
}

// More lights than the first shader accepted: a grid of points and two rows of spots
static void manyLights() {
	object("data/cube.obj", glm::vec3(0, -1, 0), glm::vec3(0), glm::vec3(8, 0.5, 6));
	for (int i = 0; i < 40; i++) {
		OBDLight *l = engine->createLight(OBDColor(i % 3 == 0, i % 3 == 1, i % 3 == 2, 1), 1, 0, i < 24 ? 8 : 0);
		l->setPosition(glm::vec3(1.8 * (i % 8) - 6.3, i < 24 ? 0 : 3, 2 * (i / 8) - 4));
		if (i < 24) continue;
		l->setType(OBDEnums::LIGHT_SPOT);
		l->setAngle(14);
	}
	look(glm::vec3(0, 9, 9), glm::vec3(0, 0, 0));
}

// Many copies around the camera, most of them out of sight, and every material of a group
static void crowd() {
	light(OBDColor(1, 1, 1, 1), 1, glm::vec3(0, 20, 0));
	for (int x = -5; x <= 5; x++) for (int z = -5; z <= 5; z++) {
		if (x == 0 && z == 0) continue;
		object((x + z) % 2 ? "data/cube.obj" : "data/multi.obj", glm::vec3(4 * x, 0, 4 * z), glm::vec3(20 * z, 15 * x, 0));
	}
	look(glm::vec3(0, 3, 0), glm::vec3(5, 0, -8));
}

// ------------------------------------------------------------------------------------------------------

static Pixels draw() {
	Pixels p(W * H * 3);
	engine->draw();
	engine->draw(); // The state left by a frame must not change the next one
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, p.data());
	CHECK(glGetError() == GL_NO_ERROR);
	return p;
}

// Run-length encoded TGA. Its rows go from bottom to top, like the ones of OpenGL
static void save(std::string path, const Pixels &p) {
	unsigned char header[18] = {0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, W & 255, W >> 8, H & 255, H >> 8, 24, 0};
	std::ofstream f(path, std::ios::binary);
	f.write((char*) header, sizeof(header));
	for (int y = 0; y < H; y++) {
		for (int x = 0, n; x < W; x += n) {
			const unsigned char *c = &p[(y * W + x) * 3];
			for (n = 1; n < 128 && x + n < W && std::equal(c, c + 3, c + n * 3); n++);
			const unsigned char packet[] = {(unsigned char) (127 + n), c[2], c[1], c[0]};
			f.write((const char*) packet, sizeof(packet));
		}
	}
}

// Number of pixels that differ in more than the tolerance
static int compare(const Pixels &a, const Pixels &b, int tolerance) {
	int different = 0;
	for (int i = 0; i < W * H; i++) {
		bool d = false;
		for (int c = 0; c < 3; c++) d |= std::abs(a[i*3+c] - b[i*3+c]) > tolerance;
		different += d;
	}
	return different;
}

// Culling must not change a single pixel, wherever the camera is. Sorting must not either, unless
// there are transparent meshes
static void checkOptimizations(bool transparent) {
	for (int i = 0; i < 60; i++) {
		glm::vec3 from(12 * std::sin(i * 1.7), 6 * std::sin(i * 0.9), 12 * std::cos(i * 1.1));
		look(from, from + glm::vec3(std::cos(i * 2.3), 0.6 * std::sin(i * 1.3), std::sin(i * 2.3)));
		Pixels normal = draw();
		engine->setFrustumCulling(false);
		CHECK(compare(normal, draw(), 0) == 0);
		engine->setMeshSorting(false);
		if (!transparent) CHECK(compare(normal, draw(), 0) == 0);
		engine->setFrustumCulling(true);
		engine->setMeshSorting(true);
	}
}

// The result cannot depend on the order of the lights, and without them everything is black
static void checkLights() {
	glm::vec3 positions[] = {glm::vec3(5, 0, 0), glm::vec3(-5, 0, 0), glm::vec3(0, 5, 0)};
	OBDColor colors[] = {OBDColor(1, 0.2, 0.2, 1), OBDColor(0.2, 1, 0.2, 1), OBDColor(0.2, 0.2, 1, 1)};
	Pixels first;
	int order[] = {0, 1, 2};
	do {
		std::vector<OBDLight*> all;
		for (int i : order) all.push_back(light(colors[i], 1, positions[i]));
		Pixels p = draw();
		if (first.empty()) first = p;
		CHECK(compare(first, p, 1) == 0);
		for (OBDLight *l : all) delete l;
	} while (std::next_permutation(order, order + 3));
	Pixels dark = draw();
	CHECK(compare(first, dark, 1) > 0 && compare(dark, Pixels(W * H * 3, 0), 0) == 0);
}

int main(int argc, char **argv) {
	std::map<std::string, void (*)()> scenes = {
		{"transforms", transforms}, {"hierarchy", hierarchy}, {"terrain", terrain}, {"transparency", transparency},
		{"lights", lights}, {"mixed", mixed}, {"orthographic", orthographic}, {"crowd", crowd}, {"particles", particles}, {"spots", spots},
		{"glasses", glasses}, {"manyLights", manyLights}, {"behindGlass", behindGlass}, {"opacity", opacity},
		{"ambient", ambient}, {"dissolve", dissolve}, {"attached", attached}, {"aura", aura},
	};
	if (argc < 2) return 2;
	std::string name = argv[1];
	if (name == "--list") {
		for (auto &s : scenes) printf("%s\n%s:old\n", s.first.c_str(), s.first.c_str());
		for (std::string name : {"mixed", "particles", "behindGlass"}) printf("%s:plain\n", name.c_str());
		for (std::string name : {"attached", "aura"}) printf("%s:hand\n", name.c_str());
		return 0;
	}
	// The same scene with the vertex shader without instances: applications may have copies of it
	std::string test = name;
	if (name.size() > 4 && name.substr(name.size() - 4) == ":old") {
		name.resize(name.size() - 4);
		std::swap(vertexShader, ownVertexShader);
	}
	// The same scene without nodes with the shader of each kind of entity
	if (name.size() > 6 && name.substr(name.size() - 6) == ":plain") {
		name.resize(name.size() - 6);
		plainNodes = true;
	}
	// The same scene with the final positions
	if (name.size() > 5 && name.substr(name.size() - 5) == ":hand") {
		name.resize(name.size() - 5);
		byHand = true;
	}
	if (!scenes.count(name)) return 2;

	START();
	createContext(false);
	createFramebuffer(W, H);
	engine = new OBDEngine();
	engine->Init(W, H);
	engine->createShaderProgram("default", vertexShader, SHADERS "fragmentShader.glsl");
	engine->setCurrentShaderProgram("default");
	camera = engine->createCamera(1000, 45);
	scenes[name]();
	// Known errors, without consequences: Init enables GL_TEXTURE_2D, which the core profile rejects,
	// and TCache::generateAllIDs binds uniform blocks that some shaders do not have
	while (glGetError() != GL_NO_ERROR);
	Pixels p = draw();

	if (name == "lights") {
		for (OBDLight *l : sceneLights) delete l;
		checkLights();
		light(OBDColor(1, 1, 1, 1), 1, glm::vec3(4, 8, 10));
	}

	std::string path = "reference/" + name + ".tga";
	if (argc > 2 && std::string(argv[2]) == "--update") {
		save(path, p);
	} else {
		int w, h, channels;
		stbi_set_flip_vertically_on_load(1);
		unsigned char *data = stbi_load(path.c_str(), &w, &h, &channels, 3);
		CHECK(data && w == W && h == H);
		int different = compare(p, Pixels(data, data + W * H * 3), TOLERANCE);
		if (different) printf("%d different pixels\n", different);
		if (different > MAX_DIFFERENT_PIXELS) save("build/" + test + ".tga", p);
		CHECK(different <= MAX_DIFFERENT_PIXELS);
		checkOptimizations(name == "transparency" || name == "mixed" || name == "glasses" || name == "behindGlass" || name == "opacity" || name == "dissolve" || name == "aura");
	}
	PASS();
}
