// Behaviour and ownership tests, over a fake OpenGL and a fake FFmpeg.
// Usage: unit --list | unit <test>. Must be run from the folder tests/.
#include "OBDEngine.h"
#include "OBDParticleSystem.h"
#include "Graphics/TCubemapTexture.h"
#include "Graphics/Frustum.h"

#include <chrono>
#include <fstream>
#include <random>
#include <set>
#include <thread>

#include "Graphics/TParticleSystem.h"
#include "check.h"

#include <sstream>
#include "fake/gl.h"

extern bool ffmpeg_no_decoder;
extern int ffmpeg_frames, ffmpeg_shown, ffmpeg_conversions;

#define VERTEX "data/vertex.glsl"
#define FRAGMENT "data/fragment.glsl"

// An engine with a camera and a light
struct Scene {
	OBDEngine *engine;
	OBDCamera *camera;
	OBDLight *light;

	Scene() {
		engine = new OBDEngine();
		engine->Init(100, 100);
		engine->createShaderProgram("default", VERTEX, FRAGMENT);
		engine->setCurrentShaderProgram("default");
		camera = engine->createCamera(1000, 45);
		camera->setCameraPosition(glm::vec3(5, 5, 5));
		camera->setTargetPosition(glm::vec3(0, 0, 0));
		light = engine->createLight(OBDColor(1, 1, 1, 1), 1, 1, 1);
	}

	int draw() {
		gl_reset();
		engine->draw();
		return gl_draws;
	}

	void end() {
		delete camera;
		delete light;
		delete engine;
	}
};

struct Affector : OBDParticleAffector {
	std::vector<int> data = std::vector<int>(50);
	void affect(i32, i32, const std::vector<TParticle*>&) {}
};

static const OBDEnums::TextureTypes DIFFUSE = OBDEnums::TextureTypes::TEXTURE_DIFFUSE;

static glm::mat4 entityMatrix(OBDEntity *e) {
	glm::mat4 m(1);
	for (TNode *n = e->getLastNode();; n = n->getParent()) {
		m = ((TTransform*) n->getEntity())->getMatrix() * m;
		if (n == e->getFirstNode()) return m;
	}
}

// ---- Ownership -------------------------------------------------------------------------------

static void nodes() {
	Scene s;
	{
		TNode root;
		TNode *middle = new TNode(new TTransform(), &root);
		std::vector<TNode*> children;
		for (int i = 0; i < 4; i++) children.push_back(new TNode(new TTransform(), middle));
		children[0]->setParent(&root);
		children[0]->setParent(&root);
		CHECK(children[0]->getParent() == &root);
		children[1]->setParent(nullptr);
		middle->removeEntity();
		CHECK(!middle->getEntity());
		middle->setEntity(new TTransform());
		middle->setEntity(new TTransform());
		delete middle;
		for (TNode *n : children) {
			if (n != children[0]) CHECK(!n->getParent());
			delete n;
		}
	}
	s.end();
}

static void childFirst() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDObject *a = s.engine->createObject(n, 7, "data/m.obj", true);
	OBDObject *b = s.engine->createObject(n, 8, "data/m.obj", true);
	CHECK(s.draw() == 4);
	delete a;
	CHECK(s.draw() == 2);
	OBDLine line;
	line.start = glm::vec3(0, 0, 100);
	line.end = glm::vec3(0, 0, -100);
	b->getMeshes()->begin()->second->setBoundingBox(glm::vec3(-1), glm::vec3(1));
	CHECK(n->getCollisionID(line) == std::vector<u32>{8});
	delete b;
	delete n;
	CHECK(s.draw() == 0);
	s.end();
}

static void parentFirst() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDObject *o = s.engine->createObject(n, 7, "data/m.obj", true);
	CHECK(s.draw() == 2);
	delete n;
	CHECK(s.draw() == 0);
	delete o;
	CHECK(s.draw() == 0);
	s.end();
}

static void engineFirst() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDObject *o = s.engine->createObject(n, 7, "data/m.obj", true);
	OBDSceneNode *a = s.engine->createShaderedSceneNode("a", VERTEX, FRAGMENT);
	OBDSceneNode *b = s.engine->createShaderedSceneNode(n, "b", VERTEX, FRAGMENT);
	OBDImage *i = s.engine->createImage(a, s.engine->getRegisteredShaderProgram("a"), "data/t.png");
	s.draw();
	s.end();
	delete i;
	delete a;
	delete b;
	delete o;
	delete n;
}

static void entities() {
	Scene s;
	OBDEntity *o = s.engine->createObject(7, "data/m.obj", true);
	OBDEntity *t = s.engine->createTerrain("data/height.png", 0, 1, 1);
	delete o;
	delete t;
	s.end();
}

static void animation() {
	Scene s;
	OBDAnimation *a = s.engine->createAnimation({"data/m.obj", "data/m.obj", "data/m.obj"}, "data/m.mtl", true);
	a->updateFrame();
	CHECK(s.draw() == 1);
	a->updateFrame();
	CHECK(s.draw() == 1);
	delete a;
	CHECK(s.draw() == 0);
	s.end();
}

static void terrain() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDTerrain *t = s.engine->createTerrain(n, "data/height.png", 0, 1, 1);
	CHECK(s.draw() == 1);
	delete n;
	CHECK(s.draw() == 0);
	delete t;
	s.end();
}

static void particles() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDParticleSystem *p = new OBDParticleSystem(n, glm::vec3(1, 2, 3));
	p->addAffector(new Affector());
	p->clearAffectors();
	p->addAffector(new Affector());
	p->createEmiter();
	p->createEmiter();
	OBDParticleEmiter *e = new OBDParticleEmiter();
	OBDColor *shared = new OBDColor(1, 1, 1, 1);
	e->setMaxStartColor(shared);
	e->setMinStartColor(shared);
	e->setMaxStartColor(new OBDColor(1, 0, 0, 1));
	e->setMinStartColor(new OBDColor(1, 0, 0, 1));
	e->setMinStartColor(e->getMinStartColor());
	p->setEmiter(e);
	p->setEmiter(e);
	s.draw();
	delete p;
	delete new OBDParticleSystem(n, glm::vec3(0, 0, 0));
	delete new OBDParticleEmiter();
	s.draw();
	delete n;
	s.end();
}

static void video() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDVideo *v = new OBDVideo(n, s.engine->getRegisteredShaderProgram("default"), "video");
	s.draw();
	delete v;
	s.draw();
	delete n;
	s.end();
}

// ---- Materials and textures --------------------------------------------------------------------

// getY gives the height of the pixels, whatever the shape of the image and the step
static void terrainHeights() {
	Scene s;
	ResourceIMG image;
	image.load("data/wide.png");
	const int w = image.getWidth(), h = image.getHeight();
	CHECK(w == 40 && h == 20 && image.getChannels() == 1);
	for (int step = 1; step <= 4; step++) {
		OBDTerrain *t = s.engine->createTerrain("data/wide.png", 1, 3, step);
		// Also in the borders. The pixels between two vertices are inside, but have not their own height
		const int lastX = (w - 1) / step * step, lastZ = (h - 1) / step * step;
		f32 y;
		for (int x = 0; x <= lastX; x += step) for (int z = 0; z <= lastZ; z += step) {
			f32 expected = image.getResource()[z * w + x] / 127.5f * 3;
			CHECK(t->getY(x, z, y) && std::abs(y - expected) < 0.01);
		}
		CHECK(!t->getY(lastX + 0.01, 1, y) && !t->getY(1, lastZ + 0.01, y));
		delete t;
	}
	s.end();
}

// The slope and the texture are the same with any step
static void terrainSteps() {
	TerTerrain fine, coarse;
	fine.setHeightsFromTexture("data/wide.png", 1, 3, 1);
	coarse.setHeightsFromTexture("data/wide.png", 1, 3, 3);
	CHECK(fine.width == 40 && fine.depth == 20 && coarse.width == 14 && coarse.depth == 7);
	// A plane of 45 degrees
	for (TerTerrain *t : {&fine, &coarse}) {
		for (int x = 0; x < t->width; x++) for (int z = 0; z < t->depth; z++) t->setHeightAt(x, z, x * t->step);
		t->buildMesh();
	}
	for (int x = 0; x < coarse.width; x++) for (int z = 0; z < coarse.depth; z++) {
		const float *a = coarse.vertices + 8 * (x * coarse.depth + z), *b = fine.vertices + 8 * (3 * x * fine.depth + 3 * z);
		for (int i = 0; i < 8; i++) CHECK(std::abs(a[i] - b[i]) < 1e-5);
		CHECK(std::abs(a[3] + std::sqrt(0.5)) < 1e-5 && std::abs(a[4] - std::sqrt(0.5)) < 1e-5);
	}

	Scene s;
	for (int step : {0, -1, 10, 20, 100}) {
		std::string error;
		try {
			s.engine->createTerrain("data/wide.png", 1, 3, step);
		} catch (OBDError &e) {
			error = e.what();
		}
		CHECK(error.find("40x20") != std::string::npos && error.find("step " + std::to_string(step)) != std::string::npos);
	}
	delete s.engine->createTerrain("data/wide.png", 1, 3, 9);
	CHECK(s.draw() == 0);
	s.end();
}

// Only what is between the two ends, which are included
static void terrainLines() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDTerrain *t = s.engine->createTerrain(n, "data/wide.png", 1, 3, 1);
	auto check = [&]() {
		const glm::mat4 world = entityMatrix(n) * entityMatrix(t), inverse = glm::inverse(world);
		for (int i = 0; i < 100; i++) {
			OBDLine line;
			line.start = world * glm::vec4(1.3 + 0.37 * i, 20, 1.2 + (i * 7 % 17), 1);
			line.end = world * glm::vec4(1.3 + 0.37 * i, -20, 1.2 + (i * 7 % 17), 1);
			glm::vec3 p, q(1, 2, 3);
			CHECK(t->getRayCollision(line, p));
			const OBDLine whole = line;
			// Up to it, from it, and without reaching it from both sides
			line.end = p;
			CHECK(t->getRayCollision(line, q) && glm::distance(p, q) < 0.01);
			line.start = p;
			line.end = whole.end;
			CHECK(t->getRayCollision(line, q) && glm::distance(p, q) < 0.01);
			q = glm::vec3(1, 2, 3);
			line.start = whole.start;
			line.end = glm::mix(whole.start, p, 0.99f);
			CHECK(!t->getRayCollision(line, q));
			line.start = glm::mix(p, whole.end, 0.01f);
			line.end = whole.end;
			CHECK(!t->getRayCollision(line, q));
			line.end = line.start;
			CHECK(!t->getRayCollision(line, q) && q == glm::vec3(1, 2, 3));
		}
	};
	check();
	t->setPosition(glm::vec3(100, 5, -30));
	t->setScale(glm::vec3(2, 3, 2));
	n->setRotation(glm::vec3(20, 35, 10));
	check();
	delete t;
	delete n;
	s.end();
}

static void terrainRays() {
	Scene s;
	OBDTerrain *t = s.engine->createTerrain("data/wide.png", 1, 3, 1);
	int hits = 0;
	for (int i = 0; i < 200; i++) {
		// Almost horizontal, so they cross several hills
		OBDLine ray;
		ray.start = glm::vec3(-5, 7 + 0.01 * i, 2.3 + 0.07 * i);
		ray.end = glm::vec3(45, 0.02 * i, 9.7);
		glm::vec3 p = t->getRayCollision(ray);
		if (p == glm::vec3(0)) continue;
		hits++;
		CHECK(std::abs(p.y - t->getY(p.x, p.z)) < 0.05);
		// Nothing before it
		for (f32 k = 0; k < 0.98; k += 0.01) {
			glm::vec3 q = glm::mix(ray.start, p, k);
			if (q.x > 0.1 && q.x < 38.9 && q.z > 0.1 && q.z < 18.9) CHECK(q.y > t->getY(q.x, q.z) - 0.05);
		}
	}
	CHECK(hits > 100);

	// Parallel to an axis and exactly over the lines of the mesh
	for (int x = 1; x < 39; x++) {
		OBDLine ray;
		ray.start = glm::vec3(x, 30, 40);
		ray.end = glm::vec3(x, -10, 0);
		glm::vec3 p = t->getRayCollision(ray);
		CHECK(p != glm::vec3(0) && p.x == x);
	}
	delete t;
	s.end();
}

// What is set is what is read, and the last call wins
static void transformations() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode(), *m = s.engine->createSceneNode();
	auto matrix = [](TNode *node) { return ((TTransform*) node->getEntity())->getMatrix(); };
	auto rotation = [&](OBDSceneNode *node) { return matrix(node->getLastNode()->getParent()); };
	auto same = [](glm::mat4 a, glm::mat4 b) {
		for (int i = 0; i < 4; i++) if (glm::distance(a[i], b[i]) > 1e-4) return false;
		return true;
	};

	CHECK(n->getScale() == glm::vec3(1) && n->getRotation() == glm::vec3(0) && n->getActive());
	n->scale(glm::vec3(2, 3, 4));
	n->scale(glm::vec3(2));
	CHECK(n->getScale() == glm::vec3(4, 6, 8));
	n->setScale(glm::vec3(5));
	n->setScale(glm::vec3(1, 2, 3));
	CHECK(n->getScale() == glm::vec3(1, 2, 3));
	CHECK(same(matrix(n->getLastNode()), glm::scale(glm::mat4(1), glm::vec3(1, 2, 3))));

	m->setRotation(glm::vec3(10, 20, 30));
	n->rotate(glm::vec3(0, 1, 0), 50);
	n->setRotation(glm::vec3(70, -40, 5));
	n->setRotation(glm::vec3(10, 20, 30));
	CHECK(same(rotation(n), rotation(m)) && n->getRotation() == glm::vec3(10, 20, 30));

	// The angles read after rotate() give the same rotation
	for (int i = 0; i < 50; i++) {
		n->rotate(glm::normalize(glm::vec3(std::sin(i), 1, std::cos(3 * i))), 25 * i);
		m->setRotation(n->getRotation());
		CHECK(same(rotation(n), rotation(m)));
	}
	for (int sign = -1; sign <= 1; sign += 2) {
		n->setRotation(glm::vec3(30, 0, 0));
		n->rotate(glm::vec3(0, 1, 0), 90 * sign);
		m->setRotation(n->getRotation());
		CHECK(same(rotation(n), rotation(m)));
	}

	n->setActive(false);
	CHECK(!n->getActive());
	delete n;
	delete m;
	s.end();
}

// Each entity scales, rotates and moves, in that order, and then its parent does the same
static void hierarchy() {
	gl_instancing = 1;
	Scene s;
	s.engine->setFrustumCulling(false);
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDObject *o = s.engine->createObject(n, 1, "data/glass.obj", true);
	auto at = [&](glm::vec3 point, glm::vec3 expected) {
		s.draw();
		CHECK(glm::distance(glm::vec3(o->getWorldMatrix() * glm::vec4(point, 1)), expected) < 1e-4);
		return glm::distance(glm::vec3(glm::make_mat4(gl_log[0].model) * glm::vec4(point, 1)), expected) < 1e-4;
	};
	const glm::vec3 center(0), x(1, 0, 0);

	// The scale and the rotation do not move the object
	o->setPosition(glm::vec3(5, 0, 0));
	o->setScale(glm::vec3(2, 1, 1));
	CHECK(at(center, glm::vec3(5, 0, 0)) && at(x, glm::vec3(7, 0, 0)));
	o->setRotation(glm::vec3(0, 0, 90));
	CHECK(at(center, glm::vec3(5, 0, 0)) && at(x, glm::vec3(5, 2, 0)));

	// Boxes: the cube goes from -1 to 1
	aabb::AABB box = o->getBoundingBox();
	CHECK(glm::distance(box.lowerBound, glm::vec3(4, -2, -1)) < 1e-4 && glm::distance(box.upperBound, glm::vec3(6, 2, 1)) < 1e-4);

	// The parent takes the object with it
	n->setRotation(glm::vec3(0, 0, 90));
	CHECK(at(center, glm::vec3(0, 5, 0)) && at(x, glm::vec3(-2, 5, 0)));
	n->setPosition(glm::vec3(10, 0, 0));
	n->setScale(glm::vec3(3));
	CHECK(at(center, glm::vec3(10, 15, 0)) && at(x, glm::vec3(4, 15, 0)));

	// Another parent
	OBDSceneNode *other = s.engine->createSceneNode();
	other->setPosition(glm::vec3(0, 0, 1));
	other->addChild(o);
	CHECK(at(center, glm::vec3(5, 0, 1)) && at(x, glm::vec3(5, 2, 1)));
	delete other;

	s.engine->setFrustumCulling(true);
	delete o;
	delete n;
	s.end();
}

// The questions about the terrain follow it, and the nodes above
static void movedTerrain() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDTerrain *still = s.engine->createTerrain("data/wide.png", 1, 3, 1), *t = s.engine->createTerrain(n, "data/wide.png", 1, 3, 1);
	auto world = [&](glm::vec3 p) { return glm::vec3(entityMatrix(n) * entityMatrix(t) * glm::vec4(p, 1)); };
	auto check = [&](bool heights) {
		for (int i = 0; i < 100; i++) {
			f32 x = 1.3 + 0.37 * i, z = 1.2 + (i * 7 % 17);
			glm::vec3 p(x, still->getY(x, z), z), q = world(p);
			if (heights) CHECK(std::abs(t->getY(q.x, q.z) - q.y) < 0.02);
			OBDLine line;
			line.start = world(p + glm::vec3(0, 20, 0));
			line.end = world(p - glm::vec3(0, 20, 0));
			CHECK(glm::distance(t->getRayCollision(line), q) < 0.02);
		}
	};
	check(true);
	t->setPosition(glm::vec3(100, 5, -30));
	check(true);
	t->setScale(glm::vec3(2, 3, 2));
	check(true);
	n->setRotation(glm::vec3(0, 35, 0));
	n->setPosition(glm::vec3(-7, 2, 4));
	check(true);
	// Tilted: what is above a point is not above it any more
	n->setRotation(glm::vec3(20, 35, 10));
	check(false);
	CHECK(t->getY(5000, 5000) == 0);

	// Nothing there is not the same as a height of 0
	f32 y = 7;
	CHECK(!t->getY(5000, 5000, y) && y == 7);
	OBDLine up;
	up.start = glm::vec3(5000, 0, 0);
	up.end = glm::vec3(5000, 10, 0);
	glm::vec3 point(1, 2, 3);
	CHECK(!t->getRayCollision(up, point) && point == glm::vec3(1, 2, 3) && t->getRayCollision(up) == glm::vec3(0));
	still->setPosition(glm::vec3(0, -still->getY(5, 5), 0));
	CHECK(still->getY(5, 5, y) && std::abs(y) < 1e-3);
	delete t;
	delete still;
	delete n;
	s.end();
}

// getY also answers in the four sides of the terrain, which are part of it
static void terrainBorders() {
	Scene s;
	ResourceIMG image;
	image.load("data/wide.png");
	const int w = image.getWidth(), h = image.getHeight();
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDTerrain *t = s.engine->createTerrain(n, "data/wide.png", 1, 3, 1);
	auto check = [&](f32 error) {
		const glm::mat4 world = entityMatrix(n) * entityMatrix(t);
		for (int x = 0; x < w; x++) for (int z = 0; z < h; z++) {
			glm::vec3 p = glm::vec3(world * glm::vec4(x, image.getResource()[z * w + x] / 127.5f * 3, z, 1));
			f32 y = 0;
			CHECK(t->getY(p.x, p.z, y) && std::abs(y - p.y) < error);
		}
	};
	check(1e-4);
	f32 y;
	CHECK(!t->getY(-0.01, 5, y) && !t->getY(w - 0.99, 5, y) && !t->getY(5, -0.01, y) && !t->getY(5, h - 0.99, y));
	t->setPosition(glm::vec3(100, 5, -30));
	t->setScale(glm::vec3(2, 3, 2));
	check(0.01);
	for (int angle = 5; angle < 360; angle += 10) {
		n->setRotation(glm::vec3(0, angle, 0));
		check(0.01);
	}
	// However low it is
	n->setPosition(glm::vec3(0, -20000, 0));
	check(0.02);
	delete t;
	delete n;
	s.end();
}

// A camera without position or target looks towards -Z from the origin
static void newCamera() {
	Scene s;
	OBDCamera *c = s.engine->createCamera(100, 45);
	OBDObject *o = s.engine->createObject(1, "data/cube.obj", true);
	o->setPosition(glm::vec3(0, 0, -10));
	CHECK(s.draw() == 2);
	o->setPosition(glm::vec3(0, 0, 10));
	CHECK(s.draw() == 0);
	delete o;
	delete c;
	s.end();
}

// Some drivers write messages even if everything is right
static void shaderWarnings() {
	gl_info_log = 10;
	Scene s;
	OBDSceneNode *n = s.engine->createShaderedSceneNode("bars", VERTEX, FRAGMENT);
	OBDBillboard *b = s.engine->createBillboard(n, s.engine->getRegisteredShaderProgram("bars"), glm::vec3(0), glm::vec2(1));
	CHECK(b->getNode() && b->getNode()->getParent() == n->getLastNode());
	delete b;
	delete n;
	s.end();
}

// Every mesh with the material has its texture and its changes
static void sharedMaterials() {
	Scene s;
	OBDObject *o = s.engine->createObject(1, "data/shared.obj", true);
	CHECK(o->getMeshAmount() == 2 && o->getMaterials()->size() == 1);
	for (int i = 0; i < 2; i++) {
		for (auto &m : *o->getMeshes()) CHECK(m.second->getMaterial() == o->getMaterial("checker"));
		if (i == 0) CHECK(o->getMaterial("checker")->getTexture(DIFFUSE));
		o->getMaterial("checker")->setDiffuseColor(OBDColor(0.5, 0, 0, 1));
		CHECK(s.draw() == 2 && gl_log[0].diffuse[0] == 0.5 && gl_log[1].diffuse[0] == 0.5);
		o->setMaterials((ResourceMTL*) s.engine->getResourceManager()->getResource("data/cube.mtl", true));
	}
	delete o;
	s.end();
}

static void materials() {
	Scene s;
	OBDObject *o = s.engine->createObject(7, "data/m.obj", true);
	OBDMaterial *mine = s.engine->createMaterial("data/n.mtl", "red");
	CHECK(s.draw() == 2);
	ResourceMTL other;
	other.load("data/n.mtl");
	o->setMaterials(&other);
	CHECK(o->getMeshAmount() == 2);
	CHECK(o->getMaterials()->size() == 2);
	CHECK(s.draw() == 2);
	CHECK(o->getMesh("a")->getMaterial() == o->getMaterial("red"));
	CHECK(o->getMaterial("red")->getGLSLMaterial()->diffuseColor == glm::vec4(0, 1, 0, 1));
	o->setMaterial("a", mine);
	CHECK(o->getMaterial("red") == mine);
	CHECK(s.draw() == 2);
	o->setMaterials(&other);
	CHECK(s.draw() == 2);
	CHECK(o->getMesh("a")->getMaterial() != mine);
	o->setMaterial("a", mine);
	delete o;
	delete mine;
	s.end();
}

// A group with several materials is split into meshes, and none of them can be lost
static void meshesPerMaterial() {
	Scene s;
	OBDObject *o = s.engine->createObject(7, "data/multi.obj", true);
	CHECK(o->getMeshAmount() == 6 && o->getMaterials()->size() == 6);
	CHECK(s.draw() == 6);
	delete o;
	s.end();
}

static void textures() {
	Scene s;
	OBDTexture *a = s.engine->createTexture(DIFFUSE, "data/t.png");
	OBDTexture *b = s.engine->createTexture(DIFFUSE, "data/t.png");
	OBDMaterial *m = s.engine->createMaterial("data/n.mtl", "red");
	m->setTexture(a);
	m->setTexture(b);
	m->setTexture(a);
	CHECK(m->getTexture(DIFFUSE) == a);
	m->setTexture(b);
	delete m;

	OBDTexture *shared = s.engine->createTexture(DIFFUSE, "data/t.png");
	OBDMaterial *m1 = s.engine->createMaterial("data/n.mtl", "red");
	OBDMaterial *m2 = s.engine->createMaterial("data/n.mtl", "red");
	m1->setTexture(shared);
	m2->setTexture(shared);
	delete m1;
	CHECK(m2->getTexture(DIFFUSE)->getTexture());
	delete m2;
	s.end();
}

// Format, row alignment and swizzle for images of 1 to 4 channels
static void imageChannels() {
	const char *paths[] = {"data/gray1.png", "data/gray2.png", "data/color3.png", "data/color4.png"};
	int formats[] = {GL_RED, GL_RG, GL_RGB, GL_RGBA};
	for (int c = 1; c <= 4; c++) {
		auto right = [&]() {
			if (gl_tex_format != formats[c-1] || gl_tex_internal != formats[c-1] || gl_unpack != 1) return false;
			if (c > 2) return gl_swizzle[0] == 0;
			return gl_swizzle[0] == GL_RED && gl_swizzle[1] == GL_RED && gl_swizzle[2] == GL_RED
				&& gl_swizzle[3] == (c == 1 ? GL_ONE : GL_GREEN);
		};
		ResourceIMG image;
		image.load(paths[c-1]);
		CHECK(image.getChannels() == c);
		gl_reset();
		image.setGLTexture();
		CHECK(gl_tex_uploads == 1 && right() && gl_mipmaps_after_upload);
		gl_reset();
		TCubemapTexture cube(std::vector<ResourceIMG*>(6, &image));
		CHECK(gl_tex_uploads == 6 && right());
	}
}

// ---- OpenGL objects and calls --------------------------------------------------------------------

static void openglObjects() {
	Scene s;
	OBDSceneNode *n = s.engine->createShaderedSceneNode("s", VERTEX, FRAGMENT);
	OBDShaderProgram *p = s.engine->getRegisteredShaderProgram("s");
	delete s.engine->createObject(7, "data/m.obj", true); // Loads the shared resources
	OBDObject *keep = s.engine->createObject(9, "data/m.obj", true);

	int buffers = gl_live(LIVE_BUFFERS), vaos = gl_live(LIVE_VAOS), textures = gl_live(LIVE_TEXTURES);
	auto same = [&]() {
		return gl_live(LIVE_BUFFERS) == buffers && gl_live(LIVE_VAOS) == vaos && gl_live(LIVE_TEXTURES) == textures && !gl_errors;
	};

	OBDObject *o = s.engine->createObject(8, "data/m.obj", true);
	CHECK(gl_live(LIVE_VAOS) == vaos); // Shared with the other instance
	delete o;
	CHECK(same());
	CHECK(s.draw() == 2);

	delete s.engine->createAnimation({"data/m.obj", "data/m.obj"}, "data/m.mtl", true);
	CHECK(same());

	OBDImage *i = s.engine->createImage(n, p, "data/checker.png");
	textures++; // The image belongs to the resource manager
	OBDBillboard *b = s.engine->createBillboard(n, p, glm::vec3(0, 0, 0), glm::vec2(1, 1));
	CHECK(s.draw() == 4);
	delete i;
	delete b;
	CHECK(same());

	OBDSkybox *k = s.engine->createSkybox(n, p, std::vector<std::string>(6, "data/checker.png"));
	CHECK(gl_live(LIVE_TEXTURES) == textures + 1);
	ResourceIMG image;
	image.load("data/t.png");
	k->setTexture(std::vector<ResourceIMG*>(6, &image));
	k->setTexture(std::vector<ResourceIMG*>(6, &image));
	CHECK(gl_live(LIVE_TEXTURES) == textures + 1);
	s.draw();
	delete k;
	CHECK(same());

	OBDTerrain *t = s.engine->createTerrain("data/height.png", 0, 1, 1);
	s.draw();
	delete t;
	CHECK(same());

	delete keep;
	delete n;
	s.end();
}

static void resourcesDieWithEngine() {
	Scene s;
	OBDObject *o = s.engine->createObject(7, "data/m.obj", true);
	OBDAnimation *a = s.engine->createAnimation({"data/m.obj"}, "data/m.mtl", true);
	s.draw();
	delete o;
	s.end();
	delete a;
}

// The name belongs to the last program that uses it
static void repeatedPrograms() {
	Scene s;
	OBDShaderProgram *p = s.engine->createShaderProgram("default", VERTEX, FRAGMENT);
	// The scene changes when it is told to
	OBDObject *o = s.engine->createObject(1, "data/cube.obj", true);
	s.draw();
	CHECK(gl_log[0].program != p->getShaderProgram());
	s.engine->setCurrentShaderProgram("default");
	s.draw();
	CHECK(gl_log[0].program == p->getShaderProgram());
	delete o;
	OBDSceneNode *n = s.engine->createShaderedSceneNode("default", VERTEX, FRAGMENT);
	CHECK(p != s.engine->getRegisteredShaderProgram("default"));
	delete n;
	s.end();
}

static void programs() {
	Scene s;
	OBDShaderProgram *p = s.engine->createShaderProgram("default", VERTEX, FRAGMENT);
	CHECK(p == s.engine->getRegisteredShaderProgram("default"));
	ResourceGLSL v, f;
	v.load(VERTEX);
	f.load(FRAGMENT);
	OBDShaderProgram *mine = new OBDShaderProgram(&v, &f);
	s.engine->registerShaderProgram("x", mine);
	s.engine->registerShaderProgram("y", mine);
	CHECK(gl_live(LIVE_BUFFERS) == 1); // One buffer of lights for every program
	Scene second;
	second.end();
	CHECK(gl_live(LIVE_BUFFERS) == 1);
	s.engine->setCurrentShaderProgram("default");
	s.draw();
	s.end();
	CHECK(gl_live(LIVE_BUFFERS) == 1 && gl_live(LIVE_PROGRAMS) == 1);
	delete mine;
}

static void lights() {
	Scene s;
	OBDObject *o = s.engine->createObject(7, "data/m.obj", true);
	std::vector<OBDLight*> all(1, s.light);
	for (int i = 1; i < MAX_LIGHTS + 5; i++) all.push_back(s.engine->createLight(OBDColor(1, 1, 1, 1), i + 1, 1, 1));

	auto uploaded = [&](int n) {
		long size;
		const glslLight *l = (const glslLight*) gl_uniform_buffer(1, &size);
		if (gl_light_amount != n || size != MAX_LIGHTS * 64) return false;
		// After the first ones there is room for their spots
		const glslLight *more = (const glslLight*) ((const char*) l + 64 * FIRST_LIGHTS);
		for (int i = 0; i < n; i++) if ((i < FIRST_LIGHTS ? l[i] : more[i - FIRST_LIGHTS]).intensity.x != i + 1) return false;
		return true;
	};

	for (int i = 3; i < MAX_LIGHTS + 5; i++) all[i]->setActive(false);
	s.draw();
	s.draw();
	CHECK(uploaded(3) && gl_uploads == 1); // All at once, and the materials did not change
	std::ostringstream warnings;
	std::streambuf *previous = std::cerr.rdbuf(warnings.rdbuf());
	for (int i = 3; i < MAX_LIGHTS + 5; i++) {
		all[i]->setActive(true);
		s.draw();
		CHECK(uploaded(std::min(i + 1, MAX_LIGHTS)) && !gl_errors);
		CHECK(warnings.str().empty() == (i < MAX_LIGHTS));
	}
	// Only once for each amount
	size_t length = warnings.str().size();
	s.draw();
	std::cerr.rdbuf(previous);
	CHECK(warnings.str().size() == length && warnings.str().find("69 luces") != std::string::npos);

	// Without any light, the shader has to know it too
	for (OBDLight *l : all) l->setActive(false);
	CHECK(s.draw() == 2 && gl_log[0].lights == 0 && gl_log[1].lights == 0 && gl_uploads == 0);
	all[0]->setActive(true);
	CHECK(s.draw() == 2 && gl_log[0].lights == 1 && uploaded(1));

	delete o;
	for (int i = 1; i < MAX_LIGHTS + 5; i++) delete all[i];
	s.end();
}

// Nodes with their own program receive the lights visited before them, and the ones inside
static void lightsInOtherPrograms() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDSceneNode *own = s.engine->createShaderedSceneNode(n, "own", VERTEX, FRAGMENT);
	OBDSceneNode *inner = s.engine->createShaderedSceneNode(own, "inner", VERTEX, FRAGMENT);
	OBDObject *a = s.engine->createObject(inner, 1, "data/glass.obj", true);
	OBDLight *inside = new OBDLight(inner, OBDColor(1, 1, 1, 1), 2, 1, 1);
	OBDObject *b = s.engine->createObject(inner, 2, "data/glass.obj", true);
	OBDObject *c = s.engine->createObject(own, 3, "data/glass.obj", true);
	OBDSceneNode *after = s.engine->createSceneNode();
	OBDObject *d = s.engine->createObject(after, 4, "data/glass.obj", true);

	auto lights = [&](std::vector<int> expected) {
		if (s.draw() != 4 || gl_errors) return false;
		for (int i = 0; i < 4; i++) if (gl_log[i].lights != expected[i]) return false;
		return true;
	};
	for (int frame = 0; frame < 2; frame++) CHECK(lights({1, 2, 2, 2}));
	unsigned programs[] = {gl_log[0].program, gl_log[1].program, gl_log[2].program, gl_log[3].program};
	CHECK(programs[0] == programs[1] && programs[1] != programs[2] && programs[2] != programs[3] && programs[3] != programs[0]);
	inside->setActive(false);
	for (int frame = 0; frame < 2; frame++) CHECK(lights({1, 1, 1, 1}));
	s.light->setActive(false);
	CHECK(lights({0, 0, 0, 0}));
	s.light->setActive(true);

	// Without drawing any mesh before entering
	d->setActive(false);
	OBDLight *second = s.engine->createLight(OBDColor(1, 1, 1, 1), 3, 1, 1);
	CHECK(s.draw() == 3 && gl_log[0].lights == 2 && gl_log[2].lights == 2);

	delete second;
	delete inside;
	delete a;
	delete b;
	delete c;
	delete d;
	delete after;
	delete inner;
	delete own;
	delete n;
	s.end();
}

static void materialUploads() {
	Scene s;
	OBDObject *o = s.engine->createObject(7, "data/cube.obj", true);
	OBDObject *hidden = s.engine->createObject(8, "data/glass.obj", true);
	hidden->setActive(false);
	OBDMaterial *mine = s.engine->createMaterial("data/n.mtl", "red");
	auto shininess = [&]() {
		long size;
		return ((const glslMaterial*) gl_uniform_buffer(2, &size))->shininess;
	};
	s.draw();
	s.draw();
	CHECK(gl_uploads == 1); // Only the light

	// Edited in place
	for (auto &m : *o->getMaterials()) m.second->getGLSLMaterial()->shininess = 33;
	s.draw();
	CHECK(gl_uploads == 1 + (int) o->getMeshAmount() && shininess() == 33);

	// Replaced
	mine->getGLSLMaterial()->shininess = 44;
	for (auto &m : *o->getMeshes()) o->setMaterial(m.first, mine);
	s.draw();
	CHECK(shininess() == 44);

	delete o;
	delete hidden;
	delete mine;
	s.end();
}

// ---- Frustum culling -------------------------------------------------------------------------------

// Against points of the box: if one of them is visible, the box is not outside
static void frustumBoxes() {
	std::mt19937 random(1);
	auto number = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(random); };
	auto vector = [&](float r) { return glm::vec3(number(-r, r), number(-r, r), number(-r, r)); };
	int outside = 0, visible = 0, missed = 0;
	for (int i = 0; i < 20000; i++) {
		glm::mat4 p = i % 2 ? glm::perspective(glm::radians(number(20, 120)), number(0.5, 2), 0.1f, 100.f) : glm::ortho(-9.f, 9.f, -5.f, 5.f, 0.1f, 100.f);
		glm::mat4 m = glm::translate(glm::mat4(1), vector(30));
		m = glm::rotate(m, number(0, 6), glm::normalize(vector(1) + glm::vec3(0, 2, 0)));
		m = glm::scale(m, glm::vec3(number(0.1, 5), number(0.1, 5), number(-5, -0.1)));
		glm::mat4 mvp = p * glm::lookAt(vector(10), vector(10), glm::vec3(0, 1, 0)) * m;
		glm::vec3 a = vector(2), b = a + glm::abs(vector(4));

		bool seen = false;
		for (int k = 0; k < 343 && !seen; k++) {
			glm::vec4 c = mvp * glm::vec4(glm::mix(a, b, glm::vec3(k % 7, k / 7 % 7, k / 49) / 6.f), 1);
			seen = glm::all(glm::lessThanEqual(glm::abs(glm::vec3(c)), glm::vec3(c.w)));
		}
		bool culled = isOutsideFrustum(mvp, a, b);
		CHECK(!(seen && culled));
		outside += culled;
		visible += seen;
		missed += !seen && !culled;
	}
	CHECK(outside > 2000 && visible > 2000); // Both cases were tested
	CHECK(missed < outside / 4); // Conservative, but useful

	glm::mat4 p = glm::perspective(1.f, 1.f, 0.1f, 100.f);
	CHECK(!isOutsideFrustum(p, glm::vec3(-500), glm::vec3(500))); // Around the camera
	CHECK(!isOutsideFrustum(p, glm::vec3(-1, 0, -5), glm::vec3(1, 0, -4))); // Flat
	CHECK(isOutsideFrustum(p, glm::vec3(-1, -1, 1), glm::vec3(1, 1, 2))); // Behind
	CHECK(isOutsideFrustum(p, glm::vec3(-1, -1, -120), glm::vec3(1, 1, -110))); // Too far
}

static void culling() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDObject *o = s.engine->createObject(n, 7, "data/cube.obj", true);
	OBDTerrain *t = s.engine->createTerrain("data/height.png", 0, 1, 1);
	OBDAnimation *a = s.engine->createAnimation({"data/m.obj", "data/m.obj"}, "data/m.mtl", true);
	a->updateFrame();
	OBDSceneNode *own = s.engine->createShaderedSceneNode(n, "own", VERTEX, FRAGMENT);
	OBDObject *swapped = s.engine->createObject(own, 8, "data/cube.obj", true);
	CHECK(s.engine->getFrustumCulling());
	CHECK(s.draw() == 6);

	// Everything is behind the camera now. With its own shader it is always drawn
	s.camera->setTargetPosition(glm::vec3(10, 10, 10));
	s.camera->setCameraPosition(glm::vec3(5, 50, 5));
	s.camera->setTargetPosition(glm::vec3(5, 100, 6));
	CHECK(s.draw() == 2);
	swapped->setActive(false);
	CHECK(s.draw() == 0);
	CHECK(gl_light_amount == 1);

	o->getMesh("cube")->getMeshEntity()->setCullable(false);
	CHECK(s.draw() == 1);
	o->getMesh("cube")->getMeshEntity()->setCullable(true);
	s.engine->setFrustumCulling(false);
	CHECK(s.draw() == 4);
	s.engine->setFrustumCulling(true);

	// The parent moves it into the view
	n->translate(glm::vec3(5, 80, 5.6));
	CHECK(s.draw() == 2);

	delete swapped;
	delete own;
	delete a;
	delete t;
	delete o;
	delete n;
	s.end();
}

// ---- Order of the meshes -----------------------------------------------------------------------------

static void sorting() {
	Scene s;
	std::vector<OBDObject*> objects;
	for (int i = 0; i < 10; i++) {
		objects.push_back(s.engine->createObject(i + 1, i % 2 ? "data/cube.obj" : "data/multi.obj", true));
	}
	// 6 materials in multi.obj, and the 2 of cube.obj are among them
	CHECK(s.engine->getMeshSorting());
	CHECK(s.draw() == 40);
	CHECK(gl_material_binds == 6);
	int sorted = gl_calls;
	std::multiset<std::vector<float>> colors, expected;
	for (int i = 0; i < 40; i++) colors.insert(std::vector<float>(gl_log[i].diffuse, gl_log[i].diffuse + 4));

	s.engine->setMeshSorting(false);
	CHECK(s.draw() == 40);
	CHECK(gl_material_binds == 40 && gl_calls > sorted);
	for (int i = 0; i < 40; i++) expected.insert(std::vector<float>(gl_log[i].diffuse, gl_log[i].diffuse + 4));
	CHECK(colors == expected);
	s.engine->setMeshSorting(true);

	// Edit the material of just one object: the others do not change
	objects[1]->getMaterial("plain")->getGLSLMaterial()->diffuseColor = glm::vec4(0.25, 0.5, 0.75, 1);
	for (int frame = 0; frame < 2; frame++) {
		s.draw();
		CHECK(gl_material_binds == 7);
		int edited = 0;
		for (int i = 0; i < 40; i++) edited += gl_log[i].diffuse[0] == 0.25f;
		CHECK(edited == 1);
	}
	// And back, while the buffer that is bound may be the one of another mesh
	objects[1]->getMaterial("plain")->getGLSLMaterial()->diffuseColor = objects[3]->getMaterial("plain")->getGLSLMaterial()->diffuseColor;
	s.draw();
	CHECK(gl_material_binds == 6);
	for (int i = 0; i < 40; i++) CHECK(gl_log[i].diffuse[0] != 0.25f);

	for (OBDObject *o : objects) delete o;
	s.end();
}

// What is drawn between meshes, or changes how they look, has to respect the order of the tree
static void sortingLimits() {
	Scene s;
	OBDSceneNode *before = s.engine->createSceneNode(), *middle = s.engine->createSceneNode(), *after = s.engine->createSceneNode();
	OBDObject *glass = s.engine->createObject(before, 1, "data/glass.obj", true);
	OBDObject *a = s.engine->createObject(before, 2, "data/cube.obj", true);
	OBDSceneNode *own = s.engine->createShaderedSceneNode(middle, "own", VERTEX, FRAGMENT);
	OBDObject *b = s.engine->createObject(own, 3, "data/cube.obj", true);
	OBDObject *d = s.engine->createObject(middle, 5, "data/cube.obj", true);
	OBDLight *late = new OBDLight(middle, OBDColor(1, 1, 1, 1), 1, 1, 1);
	OBDObject *c = s.engine->createObject(after, 4, "data/cube.obj", true);
	OBDCamera *second = new OBDCamera(after, 100, 100, 1000, 45);
	second->setCameraPosition(glm::vec3(7, 5, 5));
	second->setTargetPosition(glm::vec3(0, 0, 0));
	OBDObject *e = s.engine->createObject(after, 6, "data/cube.obj", true);
	unsigned normal = s.engine->getRegisteredShaderProgram("default")->getShaderProgram();
	unsigned other = s.engine->getRegisteredShaderProgram("own")->getShaderProgram();

	CHECK(s.draw() == 11);
	for (int i = 0; i < 11; i++) {
		CHECK(gl_log[i].program == (i == 2 || i == 3 ? other : normal)); // b
		CHECK(gl_log[i].lights == (i < 7 ? 1 : 2)); // c and e
		CHECK(gl_log[i].camera[0] == (i < 9 ? 5 : 7)); // e
	}
	// The glass was visited first, but it is transparent. It waits until something changes how it looks: the light
	for (int i = 0; i < 7; i++) CHECK((std::abs(gl_log[i].diffuse[0] - 0.3f) < 0.01f) == (i == 6));

	// Out of OBDEngine::draw nothing waits
	gl_reset();
	s.engine->getRootNode()->draw();
	CHECK(gl_draws == 11);
	TEntity::cache.getLights()->clear();

	delete a;
	delete glass;
	CHECK(s.draw() == 8);
	delete late;
	delete second;
	delete d;
	delete e;
	delete b;
	delete c;
	delete own;
	delete before;
	delete middle;
	delete after;
	s.end();
}

// ---- Instancing --------------------------------------------------------------------------------------

static void instancing() {
	gl_instancing = 1;
	Scene s;
	s.camera->setCameraPosition(glm::vec3(5, 5, 60)); // Sees all of them
	s.camera->setTargetPosition(glm::vec3(5, 0, 0));
	std::vector<OBDObject*> objects;
	auto add = [&](const char *path) {
		OBDObject *o = s.engine->createObject(objects.size() + 1, path, true);
		o->setPosition(glm::vec3(0.1 * objects.size(), 0, 0));
		objects.push_back(o);
	};
	// The matrix of each object must reach its two meshes
	auto positions = [&](size_t n, int meshes) {
		std::map<int, int> found;
		for (int i = 0; i < gl_objects; i++) found[std::round(gl_log[i].model[12] * 10)]++;
		if (found.size() != n) return false;
		for (auto &f : found) if (f.second != meshes) return false;
		return true;
	};

	// Few copies: one by one
	for (int i = 0; i < 3; i++) add("data/cube.obj");
	CHECK(s.draw() == 6 && gl_objects == 6 && positions(3, 2));
	int buffers = gl_live(LIVE_BUFFERS);
	// Enough of them: one call for each mesh of the model
	for (int i = 3; i < 100; i++) add("data/cube.obj");
	CHECK(s.draw() == 2 && gl_objects == 200 && positions(100, 2));
	CHECK(gl_enabled() == 0 && !gl_errors);
	CHECK(gl_live(LIVE_BUFFERS) == buffers + 97 * 4 + 1);
	CHECK(s.draw() == 2 && gl_objects == 200 && positions(100, 2));
	int calls = gl_calls;
	s.engine->setMeshSorting(false);
	CHECK(s.draw() == 200 && positions(100, 2) && gl_calls > 20 * calls);
	s.engine->setMeshSorting(true);

	// One copy with another color is drawn apart, with its own matrix, using the same VAO
	objects[50]->getMaterial("plain")->getGLSLMaterial()->diffuseColor = glm::vec4(0.25, 0, 0, 1);
	CHECK(s.draw() == 3 && gl_objects == 200 && positions(100, 2));
	for (int i = 0; i < 200; i++) if (gl_log[i].diffuse[0] == 0.25f) CHECK(std::round(gl_log[i].model[12] * 10) == 50);

	// Copies that are deleted, hidden or out of the view
	delete objects.back();
	objects.pop_back();
	objects[0]->setActive(false);
	objects[1]->setPosition(glm::vec3(0, 0, 1000));
	CHECK(s.draw() == 3 && gl_objects == 194 && positions(97, 2));

	for (OBDObject *o : objects) delete o;
	CHECK(s.draw() == 0);
	s.end();
}

// Each program receives what it uses, also when they are of different kinds
static void programKinds() {
	Scene s; // Default program without instances
	gl_instancing = 1;
	OBDSceneNode *own = s.engine->createShaderedSceneNode("own", VERTEX, FRAGMENT);
	gl_instancing = 0;
	OBDSceneNode *inner = s.engine->createShaderedSceneNode(own, "inner", VERTEX, FRAGMENT);
	OBDSceneNode *last = s.engine->createSceneNode(own);
	std::vector<OBDObject*> objects;
	for (OBDSceneNode *n : {own, inner, last}) {
		OBDObject *o = s.engine->createObject(n, objects.size() + 1, "data/glass.obj", true);
		o->setPosition(glm::vec3(1 + objects.size(), 0, 0));
		objects.push_back(o);
	}
	CHECK(s.draw() == 3);
	unsigned a = s.engine->getRegisteredShaderProgram("own")->getShaderProgram();
	unsigned b = s.engine->getRegisteredShaderProgram("inner")->getShaderProgram();
	for (int i = 0; i < 3; i++) {
		if (gl_log[i].program == b) continue; // Uses uniforms, not the attribute
		CHECK(gl_log[i].program == a); // Also after leaving the inner one
		CHECK(gl_log[i].model[12] == 1 || gl_log[i].model[12] == 3);
	}
	CHECK((gl_log[0].program == b) + (gl_log[1].program == b) + (gl_log[2].program == b) == 1);
	for (OBDObject *o : objects) delete o;
	delete last;
	delete inner;
	delete own;
	s.end();
}

// ---- Matrices ----------------------------------------------------------------------------------------

// The matrices that reach OpenGL, after every kind of change
static void matrices() {
	gl_instancing = 1;
	Scene s;
	s.engine->setFrustumCulling(false);
	OBDSceneNode *a = s.engine->createSceneNode(), *b = s.engine->createSceneNode(a), *c = s.engine->createSceneNode();
	OBDObject *o = s.engine->createObject(b, 1, "data/glass.obj", true);
	OBDObject *still = s.engine->createObject(c, 2, "data/glass.obj", true);

	// Go up from the mesh to the root, multiplying
	auto right = [&](OBDObject *object, int draw) {
		glm::mat4 expected(1);
		TNode *n = object->getMeshes()->begin()->second->getLastNode();
		for (; n; n = n->getParent()) if (n->getEntity()) expected = ((TTransform*) n->getEntity())->getMatrix() * expected;
		for (int i = 0; i < 16; i++) if (std::abs(gl_log[draw].model[i] - glm::value_ptr(expected)[i]) > 1e-4) return false;
		return true;
	};
	// Each object in a different draw. They are transparent: their order depends on the camera
	auto allRight = [&](std::vector<OBDObject*> objects) {
		if (gl_draws != (int) objects.size()) return false;
		std::set<int> used;
		for (OBDObject *object : objects) {
			int draw = 0;
			while (draw < gl_draws && (used.count(draw) || !right(object, draw))) draw++;
			if (draw == gl_draws) return false;
			used.insert(draw);
		}
		return true;
	};
	auto step = [&]() {
		// Twice: a frame must not depend on the previous one
		for (int i = 0; i < 2; i++) {
			s.draw();
			if (!allRight({o, still})) return false;
		}
		return true;
	};

	CHECK(step());
	o->getMeshes()->begin()->second->translate(glm::vec3(1, 2, 3));
	CHECK(step());
	o->rotate(glm::vec3(0, 1, 0), 30);
	CHECK(step());
	o->scale(glm::vec3(2, 1, 1));
	CHECK(step());
	b->setPosition(glm::vec3(0, 5, 0));
	CHECK(step());
	a->setRotation(glm::vec3(10, 20, 30));
	CHECK(step());

	// Changes while it is not drawn
	b->setActive(false);
	a->translate(glm::vec3(3, 0, 0));
	s.draw();
	CHECK(gl_draws == 1);
	b->setActive(true);
	CHECK(step());

	// Another parent, and back
	c->translate(glm::vec3(0, 0, 7));
	CHECK(step());
	OBDObject *third = s.engine->createObject(a, 3, "data/glass.obj", true);
	s.draw();
	third->getFirstNode()->setParent(b->getLastNode());
	s.draw();
	CHECK(allRight({o, third, still}));
	third->getFirstNode()->setParent(a->getLastNode());
	s.draw();
	CHECK(allRight({o, third, still}));

	// The rest of the methods of TTransform
	TTransform *t = (TTransform*) o->getFirstNode()->getEntity();
	std::vector<std::function<void()>> changes = {
		[&]() { t->load(glm::translate(glm::mat4(1), glm::vec3(1, 2, 3))); }, [&]() { t->invert(); }, [&]() { t->multiply(2.0f); },
		[&]() { t->multiply(glm::rotate(glm::mat4(1), 1.0f, glm::vec3(1, 0, 0))); }, [&]() { t->transpose(); }, [&]() { t->identity(); },
	};
	for (auto &change : changes) {
		change();
		s.draw();
		CHECK(allRight({o, third, still}));
	}

	s.engine->setFrustumCulling(true);
	delete third;
	delete o;
	delete still;
	delete b;
	delete a;
	delete c;
	s.end();
}

// ---- Resources -----------------------------------------------------------------------------------

static void asyncLoads() {
	std::vector<std::string> paths = {"data/m.obj", "data/m.mtl", "data/n.mtl", "data/t.png", "data/height.png", VERTEX, FRAGMENT};
	for (int round = 0; round < 60; round++) {
		ResourceManager m;
		for (auto &p : paths) {
			m.loadResource(p, false);
			m.loadResource(p, false);
		}
		for (int i = 0; i < round % 14; i++) m.Update();
		if (round % 3) {
			Resource *r = m.getResource("data/m.obj", true);
			CHECK(r && r == m.getResource("data/m.obj", true));
		}
	}
}

// Without waiting: the textures appear in some later frame
static void asyncTextures() {
	Scene s;
	auto mtl = [&]() { return (ResourceMTL*) s.engine->getResourceManager()->getResource("data/cube.mtl", true); };
	auto create = [&]() {
		OBDObject *o = s.engine->createObject(0, "data/shared.obj", false);
		s.engine->loadObjectTexturesFromMTL(o, mtl(), false);
		return o;
	};
	auto wait = [&](std::string path) {
		for (int i = 0; i < 2000 && !s.engine->getResourceManager()->getLoadedResource(path); i++) {
			s.draw();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		CHECK(s.engine->getResourceManager()->getLoadedResource(path));
	};

	// Destroyed, or with another texture, before the image is loaded
	OBDObject *o = create(), *destroyed = create(), *changed = create();
	OBDAnimation *a = s.engine->createAnimation({"data/m.obj"}, "data/cube.mtl", false);
	s.engine->loadAnimationTexturesFromMTL(a, mtl(), false);
	CHECK(!o->getMaterial("checker")->getTexture(DIFFUSE));
	OBDTexture *mine = s.engine->createTexture(DIFFUSE, "data/t.png");
	changed->getMaterial("checker")->setTexture(mine);
	delete destroyed;
	CHECK(s.draw() == 5);

	wait("data/checker.png");
	s.draw();
	OBDTexture *t = o->getMaterial("checker")->getTexture(DIFFUSE);
	CHECK(t && t->getTexture() == s.engine->getResourceManager()->getLoadedResource("data/checker.png"));
	CHECK(o->getMaterial("checker")->getGLSLActiveTextures()->diffuseTexture == 1);
	CHECK(changed->getMaterial("checker")->getTexture(DIFFUSE) == mine);
	CHECK(a->getMaterial()->getTexture(DIFFUSE));

	// Already loaded: there is nothing to wait for
	OBDObject *late = create();
	CHECK(late->getMaterial("checker")->getTexture(DIFFUSE));

	// The engine can be destroyed with textures pending
	OBDObject *glass = s.engine->createObject(0, "data/glass.obj", false);
	s.engine->loadObjectTexturesFromMTL(glass, mtl(), false);
	delete late;
	delete changed;
	delete o;
	delete a;
	s.end();
	delete glass;
}

// The boxes used to select the objects follow them, whatever moves
static void selection() {
	Scene s;
	OBDSceneNode *outer = s.engine->createSceneNode(), *n = s.engine->createSceneNode(outer);
	OBDObject *o = s.engine->createObject(n, 1, "data/glass.obj", true), *still = s.engine->createObject(n, 2, "data/glass.obj", true);
	OBDObject *unnamed = s.engine->createObject(n, 0, "data/glass.obj", true);
	still->setPosition(glm::vec3(0, 50, 0));
	// What is under a vertical line
	auto at = [&](f32 x, f32 z) {
		OBDLine line;
		line.start = glm::vec3(x, 20, z);
		line.end = glm::vec3(x, -20, z);
		return n->getCollisionID(line);
	};
	const std::vector<u32> nothing, one = {1};

	// The cube goes from -1 to 1. The other one is above the start of the line
	CHECK(at(0, 0) == one && at(5, 0) == nothing);
	o->setPosition(glm::vec3(5, 0, 0));
	CHECK(at(0, 0) == nothing && at(5, 0) == one && at(6.2, 0) == nothing);
	o->setRotation(glm::vec3(0, 45, 0));
	CHECK(at(6.2, 0) == one);
	o->setRotation(glm::vec3(0));
	o->getMeshes()->begin()->second->translate(glm::vec3(0, 0, 3));
	CHECK(at(5, 0) == nothing && at(5, 3) == one);
	o->getMeshes()->begin()->second->translate(glm::vec3(0, 0, -3));

	// Its node, and the one above
	n->setPosition(glm::vec3(0, 0, 4));
	CHECK(at(5, 0) == nothing && at(5, 4) == one);
	outer->setRotation(glm::vec3(0, 90, 0));
	CHECK(at(5, 4) == nothing && at(4, -5) == one);
	outer->setScale(glm::vec3(2));
	CHECK(at(8, -10) == one && at(9.9, -10) == one && at(10.1, -10) == nothing);
	aabb::AABB box = o->getBoundingBox();
	CHECK(glm::distance(box.lowerBound, glm::vec3(6, -2, -12)) < 1e-4 && glm::distance(box.upperBound, glm::vec3(10, 2, -8)) < 1e-4);

	delete unnamed;
	delete still;
	delete o;
	delete n;
	delete outer;
	s.end();
}

// The objects themselves, sorted, and also the ones of the nodes below
static void selectionBelow() {
	Scene s;
	OBDSceneNode *root = s.engine->createSceneNode(), *a = s.engine->createSceneNode(root), *b = s.engine->createSceneNode(a);
	OBDSceneNode *own = s.engine->createShaderedSceneNode(b, "own", VERTEX, FRAGMENT);
	std::vector<OBDSceneNode*> nodes = {own, root, b, a};
	std::vector<OBDObject*> o;
	// The same identifier in different nodes. The first one is the farthest
	for (int i = 0; i < 4; i++) {
		o.push_back(s.engine->createObject(nodes[i], 1, "data/glass.obj", true));
		o[i]->setPosition(glm::vec3(0, 0, 5 * i));
	}
	OBDObject *unnamed = s.engine->createObject(a, 0, "data/glass.obj", true);
	OBDLine line;
	line.start = glm::vec3(0.5, 0, 100);
	line.end = glm::vec3(0.5, 0, -100);
	typedef std::vector<OBDSelectable*> Objects;
	CHECK(root->getCollisions(line) == (Objects{o[3], o[2], o[1], o[0]}));
	CHECK(b->getCollisions(line) == (Objects{o[2], o[0]}));
	CHECK(s.engine->getDefaultLayer()->getCollisions(line).size() == 4);
	CHECK(root->getCollisionID(line).size() == 1);

	// Between the two ends, and in both senses
	line.end.z = 7;
	CHECK(root->getCollisions(line) == (Objects{o[3], o[2]}));
	std::swap(line.start, line.end);
	CHECK(root->getCollisions(line) == (Objects{o[2], o[3]}));
	line.start.x = line.end.x = 1.5;
	CHECK(root->getCollisions(line).empty());
	line.start = glm::vec3(0.5, 0, 100);
	line.end = glm::vec3(0.5, 0, -100);

	// Hidden
	o[3]->setActive(false);
	b->setActive(false);
	CHECK(root->getCollisions(line) == (Objects{o[1]}));
	b->setActive(true);
	// Whatever is deleted, in any order
	delete b;
	CHECK(root->getCollisions(line) == (Objects{o[1]}));
	delete own;
	for (OBDObject *i : o) delete i;
	delete unnamed;
	CHECK(root->getCollisions(line).empty());
	delete a;
	delete root;
	s.end();
}

static void windowSize() {
	Scene s;
	auto same = [](glm::mat4 a, glm::mat4 b) {
		for (int i = 0; i < 4; i++) if (glm::distance(a[i], b[i]) > 1e-4) return false;
		return true;
	};
	auto projection = [&]() {
		s.draw();
		return *TEntity::cache.getProjectionMatrix();
	};
	auto perspective = [](f32 ratio) { return glm::perspective(glm::radians(45.0f), ratio, 0.1f, 1000.0f); };
	CHECK(same(projection(), perspective(1)));
	s.engine->setWindowSize(300, 150);
	CHECK(same(projection(), perspective(2)));
	CHECK(gl_viewport[2] == 300 && gl_viewport[3] == 150);
	// Minimized
	s.engine->setWindowSize(0, 0);
	CHECK(same(projection(), perspective(2)) && gl_viewport[2] == 300);

	// In parallel: by height, and with the sides in pixels
	s.camera->setParallelProjection();
	CHECK(same(projection(), glm::ortho(0.0f, 300.0f, 150.0f, 0.0f, 0.1f, 1000.0f)));
	s.camera->setParallelProjection(10);
	CHECK(same(projection(), glm::ortho(-10.0f, 10.0f, -5.0f, 5.0f, 0.1f, 1000.0f)));
	s.engine->setWindowSize(100, 200);
	CHECK(same(projection(), glm::ortho(-2.5f, 2.5f, -5.0f, 5.0f, 0.1f, 1000.0f)));
	s.camera->setPerspectiveProjection();
	CHECK(same(projection(), perspective(0.5)));
	s.camera->setParallelProjection();
	CHECK(same(projection(), glm::ortho(-2.5f, 2.5f, -5.0f, 5.0f, 0.1f, 1000.0f)));
	s.camera->setPerspectiveProjection();

	// The images keep their size, and their distance to the center, in pixels
	OBDSceneNode *n = s.engine->createShaderedSceneNode("image", VERTEX, FRAGMENT);
	OBDImage *image = s.engine->createImage(n, s.engine->getRegisteredShaderProgram("image"), "data/t.png");
	s.draw();
	CHECK(gl_matrix[0] == 1 && gl_matrix[5] == 1);
	image->setPosition(glm::vec3(3, 0, 0));
	s.draw();
	f32 pixels = gl_matrix[0] * 100, right = gl_matrix[12] * 100;
	s.engine->setWindowSize(400, 200);
	s.draw();
	CHECK(std::abs(gl_matrix[0] * 400 - pixels) < 1e-3 && std::abs(gl_matrix[12] * 400 - right) < 1e-3 && pixels < 100);
	// In pixels from the corner, also with another size
	image->setScreenPosition(glm::vec2(100, 50));
	for (int w : {400, 300, 1000}) {
		s.engine->setWindowSize(w, 200);
		s.draw();
		CHECK(std::abs((gl_matrix[12] + 1) * w / 2 - 100) < 1e-2 && std::abs((1 - gl_matrix[13]) * 200 / 2 - 50) < 1e-2);
		CHECK(std::abs(gl_matrix[0] * w - pixels) < 1e-3);
	}
	image->setPosition(glm::vec3(3, 0, 0));
	s.draw();
	CHECK(std::abs(gl_matrix[12] * 1000 - right) < 1e-3 && gl_matrix[13] == 0);
	s.engine->setWindowSize(400, 200);
	delete image;
	delete n;

	// The ones set by hand do not change
	s.camera->getCameraEntity()->setRight(600);
	CHECK(same(projection(), perspective(3)));
	s.engine->setWindowSize(500, 500);
	CHECK(same(projection(), perspective(3)));

	// Another engine has its own size
	OBDEngine *other = new OBDEngine();
	other->Init(70, 10);
	s.camera->getCameraEntity()->followWindow();
	CHECK(same(projection(), perspective(1)));
	delete other;
	s.end();
}

static void videoPlace() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDVideo *v = s.engine->createVideo(n, s.engine->getRegisteredShaderProgram("default"), "video");
	CHECK(v->getSize() == glm::vec2(4, 4) && v->getActive());
	auto matrix = [&]() {
		s.draw();
		return std::vector<f32>(gl_matrix, gl_matrix + 16);
	};
	const std::vector<f32> whole = matrix();
	CHECK(whole[0] == 1 && whole[5] == 1 && whole[12] == 0 && whole[13] == 0);

	v->setScreenPosition(glm::vec2(30, 20), glm::vec2(40, 10));
	for (int w : {100, 400}) {
		s.engine->setWindowSize(w, 200);
		std::vector<f32> m = matrix();
		CHECK(std::abs(m[0] * w - 40) < 1e-3 && std::abs(m[5] * 200 - 10) < 1e-3);
		CHECK(std::abs((m[12] + 1) * w / 2 - 30) < 1e-3 && std::abs((1 - m[13]) * 100 - 20) < 1e-3 && std::abs(m[14] + 0.9) < 1e-5);
	}
	v->setFullScreen();
	CHECK(matrix() == whole);

	// Hidden it does not advance, neither skips anything afterwards
	v->play();
	s.draw();
	int shown = ffmpeg_shown, conversions = ffmpeg_conversions;
	v->setActive(false);
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	CHECK(s.draw() == 0 && ffmpeg_conversions == conversions);
	v->setActive(true);
	s.draw();
	CHECK(ffmpeg_shown == shown + 1 && v->getActive());
	delete v;
	delete n;
	s.end();
}

// The fake video has 100 frames per second
static void videoSpeed() {
	typedef std::chrono::steady_clock Clock;
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDShaderProgram *program = s.engine->getRegisteredShaderProgram("default");
	auto wait = [](int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); };
	auto elapsed = [](Clock::time_point since) { return std::chrono::duration<double>(Clock::now() - since).count(); };

	// Faster and slower than the video
	for (int pause : {1, 35}) {
		OBDVideo *v = s.engine->createVideo(n, program, "video");
		ffmpeg_shown = -1;
		s.draw();
		CHECK(ffmpeg_shown == -1); // Paused
		v->play();
		Clock::time_point before = Clock::now();
		s.draw();
		Clock::time_point after = Clock::now();
		CHECK(ffmpeg_shown == 0);
		ffmpeg_conversions = 0;
		int draws = 0;
		while (elapsed(before) < 0.4) {
			wait(pause);
			double least = elapsed(after);
			s.draw();
			draws++;
			CHECK(ffmpeg_shown >= 100 * least - 1.01 && ffmpeg_shown <= 100 * elapsed(before) + 0.01);
		}
		CHECK(ffmpeg_conversions <= std::min(draws, ffmpeg_shown));

		// The time of the pause does not count
		v->pause();
		int shown = ffmpeg_shown;
		wait(100);
		s.draw();
		CHECK(ffmpeg_shown == shown);
		v->play();
		s.draw();
		CHECK(ffmpeg_shown == shown + 1);
		// Neither does a long time without drawing
		wait(700);
		s.draw();
		CHECK(ffmpeg_shown == shown + 2);

		// Applications that used to play it only in the draws where a frame was due
		for (int i = 3; i < 8; i++) {
			v->pause();
			s.draw();
			v->play();
			s.draw();
			CHECK(ffmpeg_shown == shown + i);
		}
		delete v;
	}

	// Until its last frame, and again
	ffmpeg_frames = 10;
	OBDVideo *v = s.engine->createVideo(n, program, "video");
	v->play();
	for (int i = 0; i < 33; i++) { s.draw(); wait(5); }
	CHECK(ffmpeg_shown == 9);
	v->setLoop(true);
	s.draw();
	CHECK(ffmpeg_shown == 0);
	Clock::time_point before = Clock::now();
	int restarts = 0, previous = 0;
	while (elapsed(before) < 0.45) {
		wait(2);
		s.draw();
		restarts += ffmpeg_shown < previous;
		previous = ffmpeg_shown;
	}
	CHECK(restarts == 4 || restarts == 5);
	delete v;
	ffmpeg_frames = 0;
	v = s.engine->createVideo(n, program, "video");
	v->setLoop(true);
	v->play();
	s.draw();
	delete v;
	delete n;
	s.end();
}

static void spots() {
	Scene s;
	OBDObject *o = s.engine->createObject(7, "data/m.obj", true);
	OBDLight *l = s.engine->createLight(OBDColor(1, 1, 1, 1), 1, 1, 1);
	s.draw();
	s.draw();
	CHECK(gl_uploads == 1); // Nothing more if there are none
	l->setType(OBDEnums::LIGHT_SPOT);
	l->setDirection(glm::vec3(0, 0, 5));
	l->setDirection(glm::vec3(0));
	CHECK(l->getDirection() == glm::vec3(0, 0, 1));
	l->setAngle(60);
	s.draw();
	long size;
	const glslLight *lights = (const glslLight*) gl_uniform_buffer(1, &size);
	const glm::vec4 *spots = (const glm::vec4*) (lights + FIRST_LIGHTS);
	CHECK(size == MAX_LIGHTS * 64 && !gl_errors);
	CHECK(glm::distance(spots[1], glm::vec4(0, 0, 1, 0.5)) < 1e-5 && std::abs(lights[1].innerCosine - std::cos(glm::radians(48.0f))) < 1e-5);
	l->setAngle(60, 60);
	s.draw();
	lights = (const glslLight*) gl_uniform_buffer(1, &size);
	CHECK(lights[1].innerCosine > 0.5);
	delete l;
	delete o;
	s.end();
}

// Cameras and lights that the application creates by itself, in the last node
static void registered() {
	Scene s;
	OBDObject *o = s.engine->createObject(7, "data/m.obj", true);
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDLight *l = new OBDLight(n, OBDColor(1, 1, 1, 1), 1, 1, 1);
	OBDCamera *c = new OBDCamera(n, 7, 7, 1000, 45);
	c->setCameraPosition(glm::vec3(1, 2, 3));
	s.engine->setMeshSorting(false);
	s.engine->setFrustumCulling(false);
	s.draw();
	CHECK(gl_log[0].lights == 1 && gl_log[0].camera[0] == 5);
	s.engine->registerLight(l);
	s.engine->registerCamera(c);
	s.draw();
	CHECK(gl_log[0].lights == 2 && gl_log[0].camera[0] == 1);
	// Again, or the ones of the engine: nothing changes
	s.engine->registerLight(s.light);
	s.engine->registerCamera(s.camera);
	s.draw();
	CHECK(gl_log[0].lights == 2 && gl_log[0].camera[0] == 1);
	s.engine->setWindowSize(200, 100);
	s.draw();
	CHECK(std::abs((*TEntity::cache.getProjectionMatrix())[1][1] / (*TEntity::cache.getProjectionMatrix())[0][0] - 2) < 1e-4);
	s.engine->setMeshSorting(true);
	s.engine->setFrustumCulling(true);
	delete n;
	delete l;
	delete c;
	delete o;
	s.end();
}

// Nothing is left in OpenGL after End, before deleting the engine
static void end() {
	Scene s;
	OBDSceneNode *own = s.engine->createShaderedSceneNode("own", VERTEX, FRAGMENT);
	OBDObject *o = s.engine->createObject(own, 1, "data/cube.obj", true), *late = s.engine->createObject(2, "data/m.obj", true);
	s.draw();
	delete o;
	delete own;
	delete s.light;
	delete s.camera;
	delete late;
	s.engine->End();
	for (int kind = 0; kind < LIVE_KINDS; kind++) CHECK(gl_live(kind) == 0);
	CHECK(s.draw() == 0);
	s.engine->End();
	delete s.engine;
}

static void animationSpeed() {
	Scene s;
	OBDAnimation *a = s.engine->createAnimation(std::vector<std::string>(10, "data/m.obj"), "data/m.mtl", true);
	// It is seen from the beginning
	CHECK(s.draw() == 1 && a->getCurrentFrame() == 0);
	a->setFramesPerSecond(20);

	// The same speed with short and long frames
	for (f32 step : {1, 7, 40, 90, 130}) {
		a->setCurrentFrame(3);
		f32 time = 0;
		while (time < 2000) {
			a->update(step);
			time += step;
			f32 expected = 3 + time / 50;
			// The limits between two frames can round to any of them
			if (std::abs(expected - std::round(expected)) > 0.01) CHECK(a->getCurrentFrame() == (int) expected % 10);
			CHECK(s.draw() == 1);
		}
	}
	a->setCurrentFrame(0);
	a->update(1e7 + 75);
	CHECK(a->getCurrentFrame() == 1 && s.draw() == 1);
	a->update(0);
	a->update(-500);
	CHECK(a->getCurrentFrame() == 1);
	// updateFrame goes on from there
	a->updateFrame();
	CHECK(a->getCurrentFrame() == 2);
	a->setFramesPerSecond(0);
	a->update(500);
	CHECK(a->getCurrentFrame() == 2);
	// Hidden, it is stopped
	a->setFramesPerSecond(20);
	a->setActive(false);
	a->update(500);
	CHECK(a->getCurrentFrame() == 0 && s.draw() == 0);
	// It only starts again if it was hidden
	for (int i = 1; i < 5; i++) {
		a->setActive(true);
		a->update(50);
		CHECK(a->getCurrentFrame() == i);
	}
	a->setActive(false);
	a->setActive(true);
	CHECK(a->getCurrentFrame() == 0 && s.draw() == 1);
	delete a;

	// The rest of the meshes and materials are not seen, so it says it once
	std::stringstream warnings;
	std::streambuf *previous = std::cerr.rdbuf(warnings.rdbuf());
	delete s.engine->createAnimation({"data/lost.obj", "data/lost.obj"}, "data/lost.mtl", false);
	CHECK(warnings.str().find("primera malla") == std::string::npos);
	delete s.engine->createAnimation({"data/multi.obj", "data/multi.obj"}, "data/lost.mtl", false);
	std::cerr.rdbuf(previous);
	const size_t first = warnings.str().find("primera malla");
	CHECK(first != std::string::npos && warnings.str().find("primera malla", first + 1) == std::string::npos);
	s.end();
}

static void replacedTextures() {
	Scene s;
	ResourceManager *r = s.engine->getResourceManager();
	ResourceMTL *mtl = (ResourceMTL*) r->getResource("data/cube.mtl", true);
	OBDObject *loaded = s.engine->createObject(0, "data/shared.obj", true), *plain = s.engine->createObject(0, "data/shared.obj", false);
	ResourceIMG *image = (ResourceIMG*) r->getLoadedResource("data/checker.png");
	for (int i = 0; i < 2; i++) {
		loaded->setMaterials(mtl);
		OBDTexture *t = loaded->getMaterial("checker")->getTexture(DIFFUSE);
		CHECK(t && t->getTexture() == image);
		// The ones without textures go on without them
		plain->setMaterials(mtl);
		CHECK(!plain->getMaterial("checker")->getTexture(DIFFUSE));
	}
	// Until they are asked for
	s.engine->loadObjectTexturesFromMTL(plain, mtl);
	plain->setMaterials(mtl);
	CHECK(plain->getMaterial("checker")->getTexture(DIFFUSE));
	s.draw();

	// Without waiting, if they were loaded without waiting
	OBDObject *async = s.engine->createObject(0, "data/glass.obj", false);
	s.engine->loadObjectTexturesFromMTL(async, mtl, false);
	async->setMaterials(mtl);
	OBDEnums::TextureTypes alpha = OBDEnums::TextureTypes::TEXTURE_ALPHA;
	CHECK(!async->getMaterial("glass")->getTexture(alpha));
	for (int i = 0; i < 2000 && !async->getMaterial("glass")->getTexture(alpha); i++) {
		s.draw();
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	CHECK(async->getMaterial("glass")->getTexture(alpha));
	delete async;
	delete plain;
	delete loaded;
	s.end();
}

// Programs with less room, like the old copies of the shader, get only the lights that they can have
static void lightCapacity() {
	int sizes[] = {480, 640, 192, 960, 4096}, capacities[] = {10, 10, 4, 10, 30};
	for (int i = 0; i < 5; i++) {
		gl_block_size = sizes[i];
		Scene s;
		OBDObject *o = s.engine->createObject(7, "data/m.obj", true);
		gl_block_size = 4096;
		OBDSceneNode *n = s.engine->createShaderedSceneNode("new", VERTEX, FRAGMENT);
		OBDObject *other = s.engine->createObject(n, 8, "data/m.obj", true);
		std::vector<OBDLight*> all;
		for (int k = 0; k < 29; k++) all.push_back(s.engine->createLight(OBDColor(1, 1, 1, 1), 1, 1, 1));
		CHECK(s.draw() == 4 && !gl_errors);
		unsigned program = s.engine->getRegisteredShaderProgram("new")->getShaderProgram();
		for (int k = 0; k < 4; k++) CHECK(gl_log[k].lights == (gl_log[k].program == program ? 30 : capacities[i]));
		for (OBDLight *l : all) delete l;
		delete o;
		delete other;
		delete n;
		s.end();
	}
}

// Transparent meshes go from back to front, after the opaque ones
static void transparentOrder() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	n->translate(glm::vec3(0, 0, 3));
	std::vector<OBDObject*> objects;
	int positions[] = {4, -2, 7, 0, -9, 3, 1};
	for (int i = 0; i < 7; i++) {
		// Red is its position. Some of them are in a node that is displaced
		OBDObject *o = i % 2 ? s.engine->createObject(n, i + 1, "data/glass.obj", true) : s.engine->createObject(i + 1, "data/glass.obj", true);
		o->setPosition(glm::vec3(0, 0, positions[i] - (i % 2 ? 3 : 0)));
		o->getMaterial("glass")->setDiffuseColor(OBDColor(positions[i], 0, 0));
		objects.push_back(o);
	}
	OBDObject *opaque = s.engine->createObject(20, "data/cube.obj", true);
	auto order = [&]() {
		std::vector<int> v;
		const int draws = s.draw();
		for (int i = draws - 7; i < draws; i++) v.push_back(gl_log[i].diffuse[0]);
		return v;
	};
	s.engine->setFrustumCulling(false);
	std::vector<int> front = {-9, -2, 0, 1, 3, 4, 7}, back(front.rbegin(), front.rend());
	for (bool parallel : {false, true}) {
		if (parallel) s.camera->setParallelProjection(30);
		s.camera->setCameraPosition(glm::vec3(1, 2, 30));
		CHECK(order() == front);
		s.camera->setCameraPosition(glm::vec3(1, 2, -30));
		CHECK(order() == back);
		// Among them
		s.camera->setCameraPosition(glm::vec3(0, 0, 2));
		CHECK(order() == front);
	}
	// The ones at the same distance keep the order of the scene
	for (int i = 0; i < 7; i++) objects[i]->setPosition(glm::vec3(0, 0, i % 2 ? -3 : 0));
	CHECK(order() == order());
	// An invalid position does not break the rest
	objects[2]->setPosition(glm::vec3(NAN));
	CHECK(order().size() == 7);
	s.engine->setFrustumCulling(true);
	for (OBDObject *o : objects) delete o;
	delete opaque;
	delete n;
	s.end();
}

// Glass, billboards and particles, each one with its program, from back to front
static void mixedOrder() {
	Scene s;
	s.camera->setCameraPosition(glm::vec3(0, 0, 20));
	OBDSceneNode *bars = s.engine->createShaderedSceneNode("bars", VERTEX, FRAGMENT), *fire = s.engine->createShaderedSceneNode("fire", VERTEX, FRAGMENT);
	OBDSceneNode *own = s.engine->createShaderedSceneNode("own", VERTEX, FRAGMENT);
	unsigned normal = s.engine->getRegisteredShaderProgram("default")->getShaderProgram(), bar = s.engine->getRegisteredShaderProgram("bars")->getShaderProgram();
	unsigned particle = s.engine->getRegisteredShaderProgram("fire")->getShaderProgram(), mine = s.engine->getRegisteredShaderProgram("own")->getShaderProgram();

	TParticleSystem *system = new TParticleSystem();
	TNode *p = new TNode(system);
	fire->addChild(p);
	OBDBillboard *b1 = s.engine->createBillboard(bars, s.engine->getRegisteredShaderProgram("bars"), glm::vec3(0, 0, 4), glm::vec2(1));
	OBDBillboard *b2 = s.engine->createBillboard(bars, s.engine->getRegisteredShaderProgram("bars"), glm::vec3(0, 0, -4), glm::vec2(1));
	OBDObject *near = s.engine->createObject(1, "data/glass.obj", true), *far = s.engine->createObject(2, "data/glass.obj", true);
	OBDObject *inside = s.engine->createObject(own, 3, "data/glass.obj", true);
	OBDObject *opaque = s.engine->createObject(own, 4, "data/cube.obj", true);
	near->setPosition(glm::vec3(0, 0, 6));
	far->setPosition(glm::vec3(0, 0, -6));

	// Particles at -7, -5, -5, 1, 2, 5, 5.5 and 9
	std::vector<TParticle*> particles;
	for (f32 z : {5.0, -5.0, 9.0, 1.0, -7.0, 2.0, 5.5, -5.0}) {
		TParticle *t = new TParticle(OBDColor(1, 1, 1, 1), OBDColor(1, 1, 1, 1), 0, 1000, glm::vec3(0, 0, z), glm::vec3(0), glm::vec3(0), glm::vec2(1), glm::vec2(1));
		t->setPosition(glm::vec3(0, 0, z));
		particles.push_back(t);
	}
	system->setParticles(particles);

	struct Expected { unsigned program; int first, count; };
	std::vector<Expected> expected = {
		{particle, 0, 6}, {normal, 0, 0}, {particle, 6, 12}, {bar, 0, 4}, {mine, 0, 0}, {particle, 18, 12},
		{bar, 0, 4}, {particle, 30, 12}, {normal, 0, 0}, {particle, 42, 6},
	};
	for (int round = 0; round < 2; round++) {
		int draws = s.draw(), before = draws - expected.size();
		CHECK(before == 2 && gl_log[0].program == mine && gl_log[1].program == mine && !gl_errors); // The opaque one
		for (size_t i = 0; i < expected.size(); i++) {
			struct gl_draw &d = gl_log[before + i];
			CHECK(d.program == expected[i].program && d.first == expected[i].first && d.count == expected[i].count && d.lights == 1);
		}
	}

	// Without sorting, in the order of the scene and without dividing
	s.engine->setMeshSorting(false);
	CHECK(s.draw() == 8);
	s.engine->setMeshSorting(true);

	// A light in the middle does not reach what was visited before
	OBDLight *late = new OBDLight(own, OBDColor(1, 1, 1, 1), 1, 1, 1);
	OBDObject *last = s.engine->createObject(own, 5, "data/glass.obj", true);
	int draws = s.draw();
	CHECK(draws == 13 && gl_log[draws - 1].lights == 2 && gl_log[draws - 1].program == mine);
	for (int i = 0; i < draws - 1; i++) CHECK(gl_log[i].lights == 1);

	delete last;
	delete late;
	delete opaque;
	delete inside;
	delete near;
	delete far;
	delete b1;
	delete b2;
	delete p;
	delete bars;
	delete fire;
	delete own;
	s.end();
}

static void copyFile(std::string from, std::string to) {
	std::ifstream in(from, std::ios::binary);
	std::ofstream out(to, std::ios::binary);
	out << in.rdbuf();
}

// Materials that are transparent without an alpha texture
static void opacity() {
	Scene s;
	s.camera->setCameraPosition(glm::vec3(0, 0, 30));
	std::vector<OBDObject*> objects;
	int positions[] = {4, -2, 7, 0};
	for (int i = 0; i < 4; i++) {
		OBDObject *o = s.engine->createObject(i + 1, "data/glass.obj", false);
		o->setPosition(glm::vec3(0, 0, positions[i]));
		o->getMaterial("glass")->setDiffuseColor(OBDColor(positions[i], 0, 0));
		objects.push_back(o);
	}
	auto glass = [&](int i) { return objects[i]->getMaterial("glass"); };
	auto order = [&]() {
		std::vector<int> v;
		const int draws = s.draw();
		for (int i = 0; i < draws; i++) v.push_back(gl_log[i].diffuse[0]);
		return v;
	};
	auto last = [&]() {
		long size;
		const glslMaterial *m = (const glslMaterial*) gl_uniform_buffer(2, &size);
		return size == 64 ? m->opacity : -1;
	};
	typedef std::vector<int> Order;
	for (int i = 0; i < 4; i++) CHECK(!glass(i)->isTransparent() && glass(i)->getOpacity() == 1);
	s.draw();
	CHECK(last() == 1);

	// The transparent ones, the last
	glass(2)->setOpacity(0.5);
	glass(3)->setTransparent(true);
	Order o = order();
	CHECK(o[2] == 0 && o[3] == 7 && last() == 0.5);
	for (int i = 0; i < 4; i++) glass(i)->setOpacity(0.25);
	CHECK(order() == (Order{-2, 0, 4, 7}) && last() == 0.25);
	s.camera->setCameraPosition(glm::vec3(0, 0, -30));
	CHECK(order() == (Order{7, 4, 0, -2}));

	// And opaque again
	glass(2)->setOpacity(3);
	CHECK(glass(2)->getOpacity() == 1 && !glass(2)->isTransparent() && order()[0] == 7);
	s.camera->setCameraPosition(glm::vec3(0, 0, 30));
	CHECK(order() == (Order{7, -2, 0, 4}));
	glass(2)->setOpacity(-1);
	CHECK(glass(2)->getOpacity() == 0 && order()[3] == 7);
	glass(3)->setOpacity(1);
	CHECK(glass(3)->isTransparent());
	glass(3)->setTransparent(false);
	CHECK(!glass(3)->isTransparent() && order()[0] == 0);
	for (OBDObject *i : objects) delete i;
	s.end();
}

// The objects are found where they hang, whatever the way they got there
static void selectionMoved() {
	Scene s;
	OBDSceneNode *a = s.engine->createSceneNode(), *b = s.engine->createSceneNode();
	OBDObject *o = s.engine->createObject(a, 1, "data/glass.obj", true), *twin = s.engine->createObject(a, 1, "data/glass.obj", true);
	twin->setPosition(glm::vec3(0, 0, 5));
	OBDLine line;
	line.start = glm::vec3(0.5, 0, 100);
	line.end = glm::vec3(0.5, 0, -100);
	typedef std::vector<OBDSelectable*> Objects;
	typedef std::vector<u32> IDs;

	// Repeated and changed identifiers
	CHECK(a->getCollisions(line) == (Objects{twin, o}) && a->getCollisionID(line) == (IDs{1, 1}));
	o->setID(7);
	CHECK(a->getCollisionID(line) == (IDs{1, 7}));
	twin->setID(0);
	CHECK(a->getCollisionID(line) == (IDs{7}) && a->getCollisions(line) == (Objects{o}));
	twin->setID(1);

	// getCollisionID has the same rules
	o->setActive(false);
	CHECK(a->getCollisionID(line) == (IDs{1}));
	o->setActive(true);
	line.end.z = 3;
	CHECK(a->getCollisionID(line) == (IDs{1}));
	line.end.z = -100;
	delete twin;

	auto check = [&](OBDSceneNode *now, OBDSceneNode *before) {
		CHECK(now->getCollisions(line) == (Objects{o}) && now->getCollisionID(line) == (IDs{7}));
		CHECK(before->getCollisions(line).empty() && before->getCollisionID(line).empty());
		before->setActive(false);
		CHECK(s.engine->getCollisions(line) == (Objects{o}));
		before->setActive(true);
		now->setActive(false);
		CHECK(s.engine->getCollisions(line).empty() && now->getCollisions(line).empty() && now->getCollisionID(line).empty());
		now->setActive(true);
	};
	check(a, b);
	b->addChild(o);
	check(b, a);
	a->addChild(o->getFirstNode());
	check(a, b);
	o->getFirstNode()->setParent(b->getLastNode());
	check(b, a);
	delete a;
	CHECK(b->getCollisions(line) == (Objects{o}));

	// An object that hangs from another one
	OBDObject *held = s.engine->createObject(2, "data/glass.obj", true);
	o->getLastNode()->addChild(held->getFirstNode());
	held->setPosition(glm::vec3(0, 0, 5));
	CHECK(b->getCollisions(line) == (Objects{held, o}) && b->getCollisionID(line) == (IDs{7}));

	// Boxes, without identifier and of a mesh
	o->setID(0);
	o->setPosition(glm::vec3(5, 0, 0));
	OBDMesh *mesh = o->getMeshes()->begin()->second;
	mesh->translate(glm::vec3(0, 3, 0));
	for (aabb::AABB box : {o->getBoundingBox(), mesh->getBoundingBox()}) {
		CHECK(glm::distance(box.lowerBound, glm::vec3(4, 2, -1)) < 1e-4 && glm::distance(box.upperBound, glm::vec3(6, 4, 1)) < 1e-4);
	}
	delete b;
	CHECK(s.engine->getCollisions(line).empty());
	delete o;
	delete held;
	s.end();
}

// Random changes: always what hangs from the root, is not hidden and is touched
static void selectionRandom() {
	Scene s;
	std::mt19937 random(5);
	auto pick = [&](int n) { return (int) (random() % n); };
	auto place = [&]() { return glm::vec3(pick(9) - 4, pick(9) - 4, pick(9) - 4); };
	std::vector<OBDSceneNode*> nodes;
	std::vector<OBDSelectable*> objects;
	size_t most = 0, animations = 0, terrains = 0;
	for (int step = 0; step < 3000; step++) {
		std::vector<OBDEntity*> all(nodes.begin(), nodes.end());
		all.insert(all.end(), objects.begin(), objects.end());
		OBDEntity *e = all.empty() ? nullptr : all[pick(all.size())];
		OBDSceneNode *n = nodes.empty() ? s.engine->getDefaultLayer() : nodes[pick(nodes.size())];
		switch (pick(8)) {
			case 0: if (nodes.size() < 12) nodes.push_back(pick(8) ? s.engine->createSceneNode(n) : s.engine->createShaderedSceneNode("n", VERTEX, FRAGMENT)); break;
			case 1:
				if (objects.size() < 30 && pick(10) == 0) {
					OBDTerrain *t = s.engine->createTerrain(n, "data/wide.png", 0, 3, 4);
					t->setID(pick(5));
					objects.push_back(t);
				}
				if (objects.size() < 30) objects.push_back(s.engine->createObject(n, pick(5), "data/glass.obj", false)); break;
			case 2: {
				if (objects.size() >= 30) break;
				OBDAnimation *animation = s.engine->createAnimation(n, {"data/glass.obj", "data/m.obj"}, "data/m.mtl", false);
				animation->setID(pick(5));
				animation->setCurrentFrame(pick(2));
				objects.push_back(animation);
				break;
			}
			case 3: if (e) e->setPosition(place()); break;
			case 4: if (e) e->setRotation(10.f * place()); break;
			case 5: if (e) e->setActive(pick(3)); break;
			case 6: {
				bool below = false;
				for (TNode *i = n->getLastNode(); e && i; i = i->getParent()) below = below || i == e->getFirstNode();
				if (!e || below) break;
				if (pick(2)) n->addChild(e);
				else e->getFirstNode()->setParent(n->getLastNode());
				break;
			}
			case 7:
				if (!e || pick(3)) break;
				nodes.erase(std::remove(nodes.begin(), nodes.end(), e), nodes.end());
				objects.erase(std::remove(objects.begin(), objects.end(), e), objects.end());
				delete e;
		}

		OBDLine line;
		// Not exactly over an edge of a box, where the rounding decides
		const glm::vec3 through = place() + glm::vec3(0.23, 0.41, 0.37), direction = glm::normalize(place() + glm::vec3(0.13, 0.27, 0.31));
		line.start = through - 500.f * direction;
		line.end = through + 500.f * direction;
		aabb::Ray ray;
		ray.rayStart = line.start;
		ray.rayInverseDirection = 1.f / direction;
		std::set<OBDSelectable*> expected, found;
		for (OBDSelectable *o : objects) {
			TNode *i = o->getFirstNode();
			while (i && i->getActive() && i != s.engine->getRootNode()) i = i->getParent();
			if (i != s.engine->getRootNode() || !o->getID()) continue;
			if (OBDTerrain *t = dynamic_cast<OBDTerrain*>(o)) {
				glm::vec3 p;
				if (t->getRayCollision(line, p)) expected.insert(o);
				continue;
			}
			aabb::Tree box;
			aabb::AABB b = o->getBoundingBox();
			box.insertParticle(1, b.lowerBound, b.upperBound);
			if (box.query(ray).size()) expected.insert(o);
		}
		const std::vector<OBDSelectable*> result = s.engine->getCollisions(line);
		found.insert(result.begin(), result.end());
		CHECK(found.size() == result.size() && found == expected);
		most = std::max(most, found.size());
		for (OBDSelectable *o : result) {
			animations += dynamic_cast<OBDAnimation*>(o) != nullptr;
			terrains += dynamic_cast<OBDTerrain*>(o) != nullptr;
		}
	}
	CHECK(most > 3 && animations > 100 && terrains > 50);
	for (OBDSelectable *o : objects) delete o;
	for (OBDSceneNode *n : nodes) delete n;
	s.end();
}

// Animations are selected as the objects are, by the frame that is seen
static void selectionAnimation() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode(), *below = s.engine->createSceneNode(n);
	// From -1 to 1, and a triangle from 0 to 1 in z = 0
	OBDAnimation *a = s.engine->createAnimation(n, {"data/glass.obj", "data/m.obj"}, "data/m.mtl", true);
	OBDObject *near = s.engine->createObject(below, 1, "data/glass.obj", true), *far = s.engine->createObject(n, 2, "data/glass.obj", true);
	near->setPosition(glm::vec3(0, 0, 5));
	far->setPosition(glm::vec3(0, 0, -5));
	auto through = [](f32 x, f32 y) {
		OBDLine line;
		line.start = glm::vec3(x, y, 100);
		line.end = glm::vec3(x, y, -100);
		return line;
	};
	typedef std::vector<OBDSelectable*> Objects;
	typedef std::vector<u32> IDs;
	const OBDLine line = through(0.5, 0.25);

	// Without identifier it is not found
	CHECK(a->getID() == 0 && !a->isSelectable());
	CHECK(s.engine->getCollisions(line) == (Objects{near, far}) && n->getCollisionID(line) == (IDs{2}));
	a->setID(7);
	CHECK(a->isSelectable());
	CHECK(s.engine->getCollisions(line) == (Objects{near, a, far}) && n->getCollisions(line) == (Objects{near, a, far}));
	CHECK(n->getCollisionID(line) == (IDs{7, 2}) && below->getCollisions(line) == (Objects{near}));
	CHECK(dynamic_cast<OBDAnimation*>(n->getCollisions(line)[1]) == a);
	delete near;
	delete far;

	// Only the frame that is seen
	auto box = [&](glm::vec3 lower, glm::vec3 upper) {
		const aabb::AABB b = a->getBoundingBox();
		return glm::distance(b.lowerBound, lower) < 1e-4 && glm::distance(b.upperBound, upper) < 1e-4;
	};
	const OBDLine onlyFirst = through(-0.5, -0.5);
	CHECK(box(glm::vec3(-1), glm::vec3(1)) && n->getCollisions(onlyFirst) == (Objects{a}));
	a->setCurrentFrame(1);
	CHECK(box(glm::vec3(0), glm::vec3(1, 1, 0)) && n->getCollisions(onlyFirst).empty() && n->getCollisions(line) == (Objects{a}));
	a->setFramesPerSecond(10);
	a->update(100);
	CHECK(a->getCurrentFrame() == 0 && n->getCollisions(onlyFirst) == (Objects{a}));

	// It follows the animation and its nodes
	a->setPosition(glm::vec3(10, 0, 0));
	a->setScale(glm::vec3(2));
	n->setPosition(glm::vec3(0, 20, 0));
	CHECK(box(glm::vec3(8, 18, -2), glm::vec3(12, 22, 2)));
	CHECK(n->getCollisions(line).empty() && n->getCollisions(through(11.5, 21.5)) == (Objects{a}));

	// Hidden, by itself or by its node
	const OBDLine there = through(10, 20);
	a->setActive(false);
	CHECK(s.engine->getCollisions(there).empty() && n->getCollisionID(there).empty());
	a->setActive(true);
	n->setActive(false);
	CHECK(s.engine->getCollisions(there).empty() && n->getCollisions(there).empty() && n->getCollisionID(there).empty());
	n->setActive(true);
	CHECK(s.engine->getCollisions(there) == (Objects{a}));
	delete a;
	CHECK(s.engine->getCollisions(there).empty());
	delete below;
	delete n;
	s.end();
}

// The objects under other programs do not hang from the default layer: they are found from the whole scene
static void selectionShaded() {
	Scene s;
	OBDSceneNode *own = s.engine->createShaderedSceneNode("own", VERTEX, FRAGMENT), *below = s.engine->createSceneNode(own);
	OBDSceneNode *layer = s.engine->getDefaultLayer();
	OBDObject *a = s.engine->createObject(1, "data/glass.obj", true), *b = s.engine->createObject(own, 1, "data/glass.obj", true);
	OBDObject *c = s.engine->createObject(below, 1, "data/glass.obj", true);
	b->setPosition(glm::vec3(0, 0, 5));
	c->setPosition(glm::vec3(0, 0, -5));
	OBDLine line;
	line.start = glm::vec3(0.5, 0, 100);
	line.end = glm::vec3(0.5, 0, -100);
	typedef std::vector<OBDSelectable*> Objects;
	CHECK(s.engine->getCollisions(line) == (Objects{b, a, c}) && own->getCollisions(line) == (Objects{b, c}));
	CHECK(layer->getCollisions(line) == (Objects{a}) && layer->getCollisionID(line).size() == 1);
	layer->setPosition(glm::vec3(10, 0, 0));
	CHECK(s.engine->getCollisions(line) == (Objects{b, c}) && layer->getCollisions(line).empty());
	layer->setPosition(glm::vec3(0, 0, 0));
	own->setActive(false);
	CHECK(s.engine->getCollisions(line) == (Objects{a}) && own->getCollisions(line).empty() && below->getCollisions(line).empty());
	own->setActive(true);
	delete own;
	CHECK(s.engine->getCollisions(line) == (Objects{a}) && below->getCollisions(line) == (Objects{c}));
	delete a;
	delete b;
	delete c;
	delete below;
	// The node outlives the engine
	OBDSceneNode *late = s.engine->createShaderedSceneNode("late", VERTEX, FRAGMENT);
	s.end();
	delete late;
}

// The vertices are only in memory while they are needed
static void geometry() {
	const std::string path = "build/geometry.obj";
	auto throws = [](std::function<void()> f) {
		try { f(); } catch (OBDError&) { return true; }
		return false;
	};
	auto inMemory = [](ResourceOBJ *r) {
		size_t n = 0;
		for (auto &m : *r->getMeshes()) n += m.second->vbo->size() + m.second->ibo->size();
		return n;
	};
	ResourceOBJ original;
	original.load("data/multi.obj");
	auto same = [&](std::map<std::string, ResourceMesh*> *meshes) {
		if (meshes->size() != original.getResource()->size()) return false;
		for (auto &m : *original.getResource()) {
			ResourceMesh *other = meshes->at(m.first);
			if (*other->vbo != *m.second->vbo || *other->ibo != *m.second->ibo || other->numIndices != m.second->ibo->size() || !other->numIndices) return false;
		}
		return true;
	};

	Scene s;
	ResourceManager *r = s.engine->getResourceManager();
	copyFile("data/cube.mtl", "build/cube.mtl");
	copyFile("data/multi.obj", path);
	OBDObject *a = s.engine->createObject(1, path, false);
	ResourceOBJ *model = (ResourceOBJ*) r->getLoadedResource(path);
	CHECK(inMemory(model) == 0);
	// More objects do not need them
	std::remove(path.c_str());
	OBDObject *b = s.engine->createObject(2, path, false);
	CHECK(s.draw() == 2 * (int) a->getMeshAmount() && inMemory(model) == 0);
	// Without the file, or with another one
	CHECK(throws([&]() { model->getResource(); }));
	copyFile("data/cube.obj", path);
	CHECK(throws([&]() { model->getResource(); }) && inMemory(model) == 0);
	copyFile("data/multi.obj", path);
	CHECK(same(model->getResource()));
	// From now on they are kept
	std::remove(path.c_str());
	OBDObject *c = s.engine->createObject(3, path, false);
	CHECK(same(model->getResource()));

	// Asked for before creating the object: the pointers are still valid
	ResourceOBJ *early = (ResourceOBJ*) r->getResource("data/multi.obj", true);
	std::vector<f32> *vbo = early->getResource()->begin()->second->vbo;
	const f32 *data = vbo->data();
	OBDObject *d = s.engine->createObject(4, "data/multi.obj", true);
	CHECK(vbo->data() == data && same(early->getMeshes()));

	// An animation only uses the first mesh: the others still have theirs, and can be used later
	OBDAnimation *animation = s.engine->createAnimation({"data/m.obj", "data/m.obj"}, "data/m.mtl", true);
	ResourceOBJ *frame = (ResourceOBJ*) r->getLoadedResource("data/m.obj");
	CHECK(frame->getMeshes()->begin()->second->vbo->empty() && inMemory(frame) > 0);
	OBDObject *e = s.engine->createObject(5, "data/m.obj", true);
	CHECK(inMemory(frame) == 0 && !gl_errors);
	s.draw();
	for (OBDObject *o : {a, b, c, d, e}) delete o;
	delete animation;
	s.end();
	std::remove("build/cube.mtl");
}

// The pixels are only in memory while they are needed
static void pixels() {
	const std::string path = "build/pixels.png";
	copyFile("data/color4.png", path);
	ResourceIMG original;
	original.load("data/color4.png");
	const size_t size = original.getWidth() * original.getHeight() * original.getChannels();
	std::string expected((char*) original.getResource(), size);
	auto throws = [](std::function<void()> f) {
		try { f(); } catch (OBDError&) { return true; }
		return false;
	};

	{
		// Read again if somebody asks for them, and kept from then on
		ResourceIMG image;
		image.load(path.c_str());
		image.setGLTexture();
		CHECK(expected == std::string((char*) image.getResource(), size));
		std::remove(path.c_str());
		CHECK(image.getResource());
	}
	CHECK(expected == std::string((char*) original.getResource(), size));
	{
		// Given before the texture: the pointer is still valid
		copyFile("data/color4.png", path);
		ResourceIMG image;
		image.load(path.c_str());
		unsigned char *p = image.getResource();
		std::remove(path.c_str());
		image.setGLTexture();
		TCubemapTexture cube(std::vector<ResourceIMG*>(6, &image));
		CHECK(p == image.getResource() && expected == std::string((char*) p, size));
	}
	{
		// Without its file, or with another image, it cannot be read again. The texture is still there
		copyFile("data/color4.png", path);
		ResourceIMG image;
		image.load(path.c_str());
		image.setGLTexture();
		std::remove(path.c_str());
		CHECK(throws([&]() { image.getResource(); }));
		int textures = gl_live(LIVE_TEXTURES);
		CHECK(throws([&]() { TCubemapTexture cube(std::vector<ResourceIMG*>(6, &image)); }) && gl_live(LIVE_TEXTURES) == textures);
		copyFile("data/wide.png", path);
		CHECK(throws([&]() { image.getResource(); }));
		copyFile("data/color4.png", path);
		CHECK(expected == std::string((char*) image.getResource(), size));
	}
	std::remove(path.c_str());
	CHECK(gl_live(LIVE_TEXTURES) == 0);
}

// Many files need a single Update
static void manyLoads() {
	const int files = 150;
	for (int i = 0; i < files; i++) copyFile("data/m.mtl", "build/load" + std::to_string(i) + ".mtl");
	{
		ResourceManager m;
		for (int k = 0; k < 3; k++) for (int i = 0; i < files; i++) m.loadResource("build/load" + std::to_string(i) + ".mtl", false);
		for (int i = 0; i < 5; i++) m.loadResource("build/missing" + std::to_string(i) + ".png", false);
		int errors = 0;
		m.Update();
		int loaded = 0;
		for (int t = 0; t < 3000 && loaded < files; t++) {
			loaded = 0;
			for (int i = 0; i < files; i++) loaded += m.getLoadedResource("build/load" + std::to_string(i) + ".mtl") != nullptr;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		CHECK(loaded == files);
		// One error in each one
		for (int t = 0; t < 300; t++) {
			try { m.Update(); } catch (OBDError&) { errors++; }
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		CHECK(errors == 5);
		// Nothing is left that would load it again
		CHECK(m.releaseUnusedResources() == files);
		m.Update();
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
		CHECK(!m.getLoadedResource("build/load0.mtl"));
		// Destroyed without waiting for the rest
		for (int i = 0; i < files; i++) m.loadResource("build/load" + std::to_string(i) + ".mtl", false);
		m.Update();
	}
	for (int i = 0; i < files; i++) std::remove(("build/load" + std::to_string(i) + ".mtl").c_str());
}

static void released() {
	Scene s;
	ResourceManager *r = s.engine->getResourceManager();
	r->releaseUnusedResources(); // The code of the shaders
	int buffers = gl_live(LIVE_BUFFERS);
	for (int round = 0; round < 3; round++) {
		OBDObject *a = s.engine->createObject(1, "data/m.obj", true), *b = s.engine->createObject(2, "data/m.obj", true);
		CHECK(gl_live(LIVE_VAOS) == 2 && gl_live(LIVE_TEXTURES) == 1);
		// The model and the image are used, and the MTL file is not
		CHECK(!r->releaseResource("data/m.obj") && !r->releaseResource("data/t.png"));
		CHECK(r->releaseUnusedResources() == 1 && !r->getLoadedResource("data/m.mtl"));
		CHECK(s.draw() == 4);
		delete a;
		CHECK(!r->releaseResource("data/m.obj") && !r->releaseResource("data/t.png") && s.draw() == 2);
		delete b;
		// Nobody uses them, but they wait until they are asked for
		CHECK(gl_live(LIVE_VAOS) == 2 && gl_live(LIVE_TEXTURES) == 1);
		if (round == 1) CHECK(r->releaseResource("data/m.obj") && r->releaseResource("data/t.png") && !r->releaseResource("data/t.png"));
		else CHECK(r->releaseUnusedResources() == 2);
		CHECK(gl_live(LIVE_VAOS) == 0 && gl_live(LIVE_TEXTURES) == 0 && gl_live(LIVE_BUFFERS) == buffers && !gl_errors);
		s.draw();
	}
	CHECK(!r->releaseResource("data/missing.obj") && r->releaseUnusedResources() == 0);

	// Animations, images, textures without a material, and the ones that the application keeps
	OBDAnimation *a = s.engine->createAnimation({"data/m.obj", "data/cube.obj"}, "data/m.mtl", false);
	OBDTexture *t = s.engine->createTexture(DIFFUSE, "data/gray1.png");
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDImage *i = s.engine->createImage(n, s.engine->getRegisteredShaderProgram("default"), "data/checker.png");
	std::shared_ptr<void> kept = r->getResource("data/n.mtl", true)->use();
	r->getResource("data/height.png", true);
	CHECK(r->releaseUnusedResources() == 2); // height.png and m.mtl
	s.draw();
	delete a;
	CHECK(r->releaseUnusedResources() == 2);
	delete t;
	CHECK(r->releaseUnusedResources() == 1);
	delete i;
	CHECK(r->releaseUnusedResources() == 1);
	kept.reset();
	CHECK(r->releaseResource("data/n.mtl"));

	// A texture that is still arriving is not lost, whenever it is loaded
	OBDObject *o = s.engine->createObject(3, "data/m.obj", false);
	for (int k = 0; k < 3; k++) s.engine->loadObjectTexturesFromMTL(o, (ResourceMTL*) r->getResource("data/m.mtl", true), false);
	for (int k = 0; k < 2000 && !o->getMaterial("red")->getTexture(DIFFUSE); k++) {
		s.draw();
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		r->releaseUnusedResources();
	}
	CHECK(o->getMaterial("red")->getTexture(DIFFUSE) && s.draw() == 2);
	delete o;
	delete n;
	kept = r->getResource("data/n.mtl", true)->use();
	s.end();
	CHECK(gl_live(LIVE_TEXTURES) == 0 && gl_live(LIVE_VAOS) == 0);
	// kept outlives the engine
}

static bool fails(std::function<void()> action) {
	try { action(); } catch (OBDError &e) { return std::string(e.what()) != ""; }
	return false;
}

// Applications can catch the errors and go on. Nothing is left in the scene, nor in memory
static void errors() {
	Scene s;
	OBDEngine *e = s.engine;
	OBDSceneNode *n = e->createSceneNode();
	OBDShaderProgram *program = e->getRegisteredShaderProgram("default");
	ResourceManager *r = e->getResourceManager();
	for (std::string path : {"no.obj", "no.mtl", "no.json", "no.png", "no_vertex.glsl", "data/unknown.glsl", "no.xyz", "no"}) {
		CHECK(fails([&]() { r->getResource(path, true); }));
		CHECK(!r->getLoadedResource(path));
	}
	CHECK(fails([&]() { e->createObject(1, "no.obj", true); }));
	CHECK(fails([&]() { e->createObject(n, 1, "data/lost.obj", true); }));
	CHECK(fails([&]() { e->createObject(1, "data/lost.obj", true); }));
	CHECK(fails([&]() { e->createAnimation({"data/m.obj", "no.obj"}, "data/cube.mtl", true); }));
	CHECK(fails([&]() { e->createAnimation({"data/m.obj"}, "data/lost.mtl", true); }));
	CHECK(fails([&]() { e->createAnimation(n, {"data/m.obj"}, "data/lost.mtl", true); }));
	CHECK(fails([&]() { e->createTerrain("no.png", 0, 1, 1); }));
	CHECK(fails([&]() { e->createSkybox(n, program, {"data/t.png"}); }));
	CHECK(fails([&]() { e->createVideo(n, program, "missing"); }));
	ffmpeg_no_decoder = true;
	CHECK(fails([&]() { e->createVideo(n, program, "video"); }));
	int programs = gl_live(LIVE_PROGRAMS), shaders = gl_live(LIVE_SHADERS);
	for (gl_broken = 1; gl_broken <= 2; gl_broken++) {
		CHECK(fails([&]() { e->createShaderProgram("broken", VERTEX, FRAGMENT); }));
		CHECK(fails([&]() { e->createShaderedSceneNode("broken", VERTEX, FRAGMENT); }));
		CHECK(gl_live(LIVE_PROGRAMS) == programs && gl_live(LIVE_SHADERS) == shaders);
	}
	gl_broken = 0;
	CHECK(s.draw() == 0);
	CHECK(n->getCollisionID(OBDLine()).empty() && e->getDefaultLayer()->getCollisionID(OBDLine()).empty());

	// Without waiting, draw() throws it, once
	OBDObject *o = e->createObject(1, "data/lost.obj", false);
	e->loadObjectTexturesFromMTL(o, (ResourceMTL*) r->getResource("data/lost.mtl", true), false);
	bool failed = false;
	for (int i = 0; i < 2000 && !failed; i++) {
		failed = fails([&]() { s.draw(); });
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	CHECK(failed);
	for (int i = 0; i < 20; i++) CHECK(s.draw() == 1);

	delete o;
	delete n;
	s.end();
}

// Remembers where the particles were
struct Spy : OBDParticleAffector {
	std::vector<TParticle*> last;
	void affect(i32, i32, const std::vector<TParticle*> &particles) { last = particles; }
};

static void particleLife() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDParticleSystem *p = s.engine->createParticleSystem(n, glm::vec3(1, 2, 3));
	auto near = [](glm::vec3 a, glm::vec3 b) { return glm::distance(a, b) < 1e-3; };
	Spy *spy = new Spy();
	p->addAffector(spy);
	p->update(1000);
	CHECK(p->getParticleAmount() == 0 && s.draw() == 0);

	// 10 per second that live for one second, 2 units per second upwards
	p->createEmiter(glm::vec3(0, 2, 0), 10, OBDColor(1, 0.5, 0, 1), 1000, 0, glm::vec2(1, 1));
	p->update(500);
	CHECK(p->getParticleAmount() == 5 && s.draw() == 1);
	// Spread over the time: born every 100 ms
	for (int i = 0; i < 5; i++) CHECK(near(spy->last[i]->getPosition(), glm::vec3(1, 2 + 0.2 * (4 - i), 3)));
	p->update(0);
	p->update(-5);
	CHECK(p->getParticleAmount() == 5);
	// However short the frames are
	for (int i = 0; i < 5000; i++) p->update(0.5);
	CHECK(p->getParticleAmount() == 10);
	p->update(1e6);
	CHECK(p->getParticleAmount() == 10);

	// The ones that already exist do not move with the system
	glm::vec3 before = spy->last.back()->getPosition();
	n->setPosition(glm::vec3(100, 0, 0));
	n->setRotation(glm::vec3(0, 0, 90));
	p->update(100);
	CHECK(near(spy->last[8]->getPosition(), before + glm::vec3(0, 0.2, 0)));
	CHECK(near(spy->last[9]->getPosition(), glm::vec3(98, 1, 3)));
	p->update(100);
	CHECK(near(spy->last[8]->getPosition(), glm::vec3(97.8, 1, 3)));

	// Hidden, and without emitting
	n->setActive(false);
	CHECK(s.draw() == 0);
	n->setActive(true);
	OBDParticleEmiter *e = new OBDParticleEmiter();
	e->setActive(false);
	p->setEmiter(e);
	p->update(500);
	CHECK(p->getParticleAmount() == 5);
	p->update(600);
	CHECK(p->getParticleAmount() == 0 && s.draw() == 0);

	// Values between the minimum and the maximum, inside the cone
	e->setActive(true);
	e->setVelocity(glm::vec3(3, 0, 0));
	e->setMaxAngle(30);
	e->setMinLifeTime(5000);
	e->setMaxLifeTime(9000);
	e->setMinParticlesPerSecond(1000);
	e->setMaxParticlesPerSecond(1000);
	e->setMinStartSize(glm::vec2(1, 2));
	e->setMaxStartSize(glm::vec2(2, 4));
	e->setMaxStartColor(new OBDColor(1, 1, 1, 1));
	e->setMinStartColor(new OBDColor(0, 0, 0, 1));
	n->setRotation(glm::vec3(0));
	p->update(1000);
	CHECK(p->getParticleAmount() == 1000);
	f32 widest = 0;
	for (TParticle *q : spy->last) {
		glm::vec3 d = q->getDirection();
		f32 angle = glm::degrees(std::acos(std::min(1.0f, d.x / glm::length(d))));
		widest = std::max(widest, angle);
		i32 life = q->getEndTime() - q->getStartTime();
		CHECK(angle < 30.1 && std::abs(glm::length(d) - 0.003) < 1e-6);
		CHECK(life >= 5000 && life <= 9000 && q->getSize().x >= 1 && q->getSize().x <= 2 && std::abs(q->getSize().y - 2 * q->getSize().x) < 1e-4);
		CHECK(q->getColor().r >= 0 && q->getColor().r <= 1 && q->getColor().r == q->getColor().b);
	}
	CHECK(widest > 28);
	delete p;
	delete n;
	s.end();
}

static void particleAffectors() {
	TParticle *p = nullptr;
	auto apply = [&](OBDParticleAffector *a, i32 now, i32 last) {
		delete p;
		// From 1000 to 3000 ms
		p = new TParticle(OBDColor(1, 0.5, 0, 0.8), OBDColor(1, 0.5, 0, 0.8), 3000, 1000, glm::vec3(2, 0, 0), glm::vec3(0), glm::vec3(0), glm::vec2(1), glm::vec2(1));
		a->affect(now, last, {p});
		delete a;
		return p;
	};
	auto near = [](glm::vec3 a, glm::vec3 b) { return glm::distance(a, b) < 1e-3; };
	CHECK(glm::distance(apply(new OBDGravityAffector(glm::vec3(0, -10, 0)), 2000, 1500)->getDirection(), glm::vec3(0, -0.005, 0)) < 1e-6);
	// Only since it was born
	CHECK(glm::distance(apply(new OBDGravityAffector(glm::vec3(0, -10, 0)), 1500, 0)->getDirection(), glm::vec3(0, -0.005, 0)) < 1e-6);
	CHECK(near(apply(new OBDAttractAffector(glm::vec3(0), 1), 2000, 1500)->getPosition(), glm::vec3(1.5, 0, 0)));
	CHECK(near(apply(new OBDAttractAffector(glm::vec3(0), 9), 2000, 1500)->getPosition(), glm::vec3(0)));
	CHECK(near(apply(new OBDAttractAffector(glm::vec3(0), -1), 2000, 1500)->getPosition(), glm::vec3(2.5, 0, 0)));
	CHECK(near(apply(new OBDRotateAffector(glm::vec3(1, 0, 0), glm::vec3(0, 0, 180)), 2000, 1500)->getPosition(), glm::vec3(1, 1, 0)));
	CHECK(std::abs(apply(new OBDScaleAffector(glm::vec2(3)), 1500, 1400)->getSize().x - 1.5) < 1e-4);
	CHECK(glm::distance(apply(new OBDFadeOutAffector(1000), 1900, 1800)->getColor().getRGBA(), glm::vec4(1, 0.5, 0, 0.8)) < 1e-4);
	CHECK(glm::distance(apply(new OBDFadeOutAffector(1000), 2500, 2400)->getColor().getRGBA(), glm::vec4(1, 0.5, 0, 0.4)) < 1e-4);
	CHECK(glm::distance(apply(new OBDFadeOutAffector(1000, OBDColor(0, 0.5, 1, 0)), 2500, 2400)->getColor().getRGBA(), glm::vec4(0.5, 0.5, 0.5, 0.4)) < 1e-4);
	delete p;
}

static void materialNames() {
	Scene s;
	OBDObject *many = s.engine->createObject(1, "data/manyusemtl.obj", false);
	CHECK(many->getMesh("only")->getMaterialName() == "red" && s.draw() == 1);
	OBDObject *o = s.engine->createObject(2, "data/usemtl.obj", false);
	CHECK(o->getMesh("first")->getMaterialName() == "" && o->getMesh("second")->getMaterialName() == "red");
	CHECK(o->getMesh("third")->getMaterial() == o->getMaterial("red") && o->getMesh("fourth")->getMaterialName() == "missing");
	CHECK(s.draw() == 5);
	delete many;
	delete o;
	s.end();
}

// The first one keeps the name, and none of them is lost
// What is wrong in a file is told with its line, and nothing out of the lists is read
static void brokenFiles() {
	const std::string path = "build/broken.obj", start = "v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvn 0 0 1\no a\n";
	auto load = [&](std::string text, std::string file) {
		std::ofstream(file, std::ios::binary) << text;
		std::string error;
		try {
			if (file.substr(file.size() - 4) == ".obj") ResourceOBJ().load(file.c_str());
			else ResourceMTL().load(file.c_str());
		} catch (OBDError &e) {
			error = e.what();
		}
		return error;
	};
	std::stringstream messages;
	std::streambuf *previous = std::cerr.rdbuf(messages.rdbuf());

	for (std::string face : {"1 2 9", "0 1 2", "1 2 -4", "1 2 x", "1/2 2/1 3/1", "1//1 2//1 3//2", "1/1/1/1 2 3", "1 2 3x", "1 2 99999999999999999999"}) {
		CHECK(load(start + "f " + face + "\n", path).find(path + ":7: ") == 0);
	}
	for (std::string line : {"v 0 0", "v 0 0 a", "v", "vt", "vt a", "vt 0 a", "vn 0 1", "v 1,5 0 0"}) {
		CHECK(load(start + line + "\nf 1 2 3\n", path).find(path + ":7: ") == 0);
	}
	for (std::string good : {"f 1 2 3", "f -3 -2 -1", "f 1/1 2/1 3/1", "f 1//1 2//1 3//1", "f 1/1/1 2/1/1 3/1/1", "f 1/ 2/ 3/", "f  1\t2  3 # face",
		"vt 0.5\nf 1/2 2/2 3/2", "v 0 0 0 1 1 1\nf 1 2 4 3", "f 1 2 \\\n3", "f \\\n1 2\\\n 3", "f 1 2 \\\r\n3\r", "v 1 \\\n1 1\nf 1 2 4",
		"f 1 2 3 \\"}) {
		CHECK(load(start + good + "\n", path) == "");
	}
	CHECK(messages.str().find("Aviso") == std::string::npos);
	// The lines that go on in the next one also count. A comment does not go on
	CHECK(load(start + "f 1 2 \\\n3\n# C:\\models\\\nf 1 2 9\n", path).find(path + ":10: ") == 0);
	CHECK(load(start + "f 1 2 3\nf 1 \\\n2 \\\n9\n", path).find(path + ":8: ") == 0);
	CHECK(load(start + "f 1 2 3\nf 1 2\nf 1\nf\n", path) == "" && messages.str().find("tiene 3 caras") != std::string::npos);

	// In a material they are warnings
	messages.str("");
	const std::string mtl = "build/broken.mtl";
	std::ofstream(mtl) << "newmtl a\nKd 0.5\nKa spectral x.rfl\nKs 1 0\nd -halo 0.5\nNs\nNi x\nillum z\nnewmtl b\nKd  1  0.5\t0 # color\nd 0.25\n";
	ResourceMTL m;
	m.load(mtl.c_str());
	ResourceMaterial *a = m.getResource()->at("a"), *b = m.getResource()->at("b");
	CHECK(a->diffuseColor == glm::vec3(0.5) && a->ambientColor == glm::vec3(1) && a->dissolve == 0.5f);
	CHECK(b->diffuseColor == glm::vec3(1, 0.5, 0) && b->dissolve == 0.25f);
	int warnings = 0;
	for (size_t i = messages.str().find("Aviso"); i != std::string::npos; i = messages.str().find("Aviso", i + 1)) warnings++;
	CHECK(warnings == 5 && messages.str().find(mtl + ":3: ") != std::string::npos);

	// Files with random changes: they are loaded, or it is an OBDError
	const std::string random[] = {start + "usemtl x\nf 1/1/1 2/1/1 3/1/1\nf 1 2 3\ng b\nusemtl y\nf -3//1 -2//1 \\\n-1//1\n",
		"newmtl a\nKa 1 1 1\nKd 1 0.5 0\nKs 0 0 0\nNs 10\nNi 1\nd 1\nillum 2\nmap_Kd t.png\nnewmtl b\nd -halo 0.5\nmap_d -s 2 2 2 -clamp on \"a\\b c.png\"\nmap_Ks -mm 0 1 t.png\n"};
	std::mt19937 dice(7);
	int right = 0;
	for (int i = 0; i < 2000; i++) {
		std::string text = random[i % 2];
		for (int k = dice() % 4; k >= 0; k--) {
			const size_t at = dice() % text.size();
			switch (dice() % 4) {
				case 0: text[at] = "0123456789-/ .#ex\n\\\""[dice() % 20]; break;
				case 1: text.erase(at, 1 + dice() % 5); break;
				case 2: text.insert(at, std::to_string((int) dice())); break;
				case 3: text[at] = dice() % 256; break;
			}
			if (text.empty()) text = " ";
		}
		right += load(text, i % 2 ? mtl : path) == "";
	}
	CHECK(right > 1000 && right < 2000);

	// Also from another thread
	std::ofstream(path) << start << "f 1 2 9\n";
	Scene s;
	ResourceManager *r = s.engine->getResourceManager();
	r->loadResource(path, false);
	std::string error;
	for (int i = 0; i < 1000 && error.empty(); i++) {
		try { r->Update(); } catch (OBDError &e) { error = e.what(); }
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	CHECK(error.find(path + ":7: ") != std::string::npos);
	s.end();
	std::cerr.rdbuf(previous);
}

// The name of a texture can have options before, quotes, and the folders of Windows
static void textureNames() {
	std::stringstream messages;
	std::streambuf *previous = std::cerr.rdbuf(messages.rdbuf());
	struct { const char *line, *path; bool warning; } lines[] = {
		{"t.png", "build/t.png", false}, {"a b.png", "build/a b.png", false}, {"  t.png  ", "build/t.png", false},
		{"-clamp on t.png", "build/t.png", false}, {"-s 2 2 2 t.png", "build/t.png", true}, {"-s 2 2.png", "build/2.png", true},
		{"-o 1 -clamp on -bm 0.5 -mm 0 1 my file.png", "build/my file.png", true}, {"-imfchan r t.png", "build/t.png", true},
		{"-mine.png", "build/-mine.png", false}, {"sub\\deep\\t.png", "build/sub/deep/t.png", false}, {"\"a b.png\"", "build/a b.png", false},
		{"/data/t.png", "/data/t.png", false}, {"C:\\data\\t.png", "C:/data/t.png", false},
		{"", "", true}, {"-s 1 1 1", "", true}, {"-clamp", "", true},
	};
	for (auto &l : lines) {
		messages.str("");
		std::ofstream("build/textures.mtl") << "newmtl a\nmap_d " << l.line << "\n";
		ResourceMTL m;
		m.load("build/textures.mtl");
		CHECK(m.getResource()->at("a")->alphaTextureMap == l.path);
		CHECK((messages.str().find("build/textures.mtl:2: ") != std::string::npos) == l.warning);
	}
	std::cerr.rdbuf(previous);

	for (auto &l : std::map<std::string, std::string>{{"sub\\a.mtl", "build/sub/a.mtl"}, {"\"a b.mtl\"", "build/a b.mtl"}, {"/data/a.mtl", "/data/a.mtl"}}) {
		std::ofstream("build/library.obj") << "mtllib " << l.first << "\nv 0 0 0\nv 1 0 0\nv 0 1 0\no a\nf 1 2 3\n";
		ResourceOBJ o;
		o.load("build/library.obj");
		CHECK(o.getDefaultMaterialPath() == l.second);
	}
}

// A file written in Windows gives the same as in Linux
static void windowsFiles() {
	const std::string obj = "mtllib windows.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\no a\nusemtl red\nf 1 2 3\n", mtl = "newmtl red\nKd 1 0 0\nmap_Kd t.png\n";
	auto write = [](std::string path, std::string text, bool windows) {
		std::ofstream f(path, std::ios::binary);
		for (char c : text) {
			if (c == '\n' && windows) f << '\r';
			f << c;
		}
	};
	for (int i = 0; i < 4; i++) {
		write("build/windows.obj", obj, i & 1);
		write("build/windows.mtl", mtl, i & 2);
		ResourceOBJ o;
		o.load("build/windows.obj");
		ResourceMTL m;
		m.load(o.getDefaultMaterialPath().c_str());
		CHECK(o.getMeshes()->at("a")->defaultMaterialName == "red");
		CHECK(m.getResource()->at("red")->diffuseTextureMap == "build/t.png");
	}
}

// The lights that hang from a node follow it, wherever they are drawn, and in any order of deletion
static void attachedLights() {
	Scene s;
	OBDObject *o = s.engine->createObject(1, "data/m.obj", false);
	auto light = [&](int i) {
		long size;
		return ((const glslLight*) gl_uniform_buffer(1, &size))[i];
	};
	auto near = [](glm::vec4 a, glm::vec3 b) { return glm::length(glm::vec3(a) - b) < 1e-4; };
	OBDSceneNode *outer = s.engine->createSceneNode(), *node = s.engine->createSceneNode(outer);
	OBDLight *l = s.engine->createLight(node, OBDColor(1, 1, 1, 1), 1, 1, 1);
	OBDLight *registered = new OBDLight(node, OBDColor(1, 1, 1, 1), 1, 1, 1);
	s.engine->registerLight(registered);
	for (OBDLight *x : {l, registered}) x->setPosition(glm::vec3(1, 0, 0));
	node->setRotation(glm::vec3(0, 90, 0));
	outer->setPosition(glm::vec3(0, 5, 0));
	s.draw();
	CHECK(gl_log[0].lights == 3 && near(light(1).position, glm::vec3(0, 5, -1)) && near(light(2).position, glm::vec3(0, 5, -1)));
	CHECK(l->getPosition() == glm::vec3(1, 0, 0));

	// A direction turns, but it does not move
	l->setType(OBDEnums::LIGHT_DIRECTIONAL);
	s.draw();
	CHECK(near(light(1).position, glm::vec3(0, 0, -1)));
	l->setDirection(glm::vec3(0, -3, 0));
	s.draw();
	CHECK(near(light(1).position, glm::vec3(0, -1, 0)) && l->getPosition() == glm::vec3(1, 0, 0));

	// Hidden with its node, or with the one above
	for (OBDSceneNode *n : {node, outer}) {
		n->setActive(false);
		s.draw();
		CHECK(gl_log[0].lights == 1);
		n->setActive(true);
	}
	s.draw();
	CHECK(gl_log[0].lights == 3);

	// Without its node, it stays with its own position
	delete l;
	delete node;
	s.draw();
	CHECK(gl_log[0].lights == 2 && near(light(1).position, glm::vec3(1, 0, 0)));
	delete outer;
	delete registered;
	s.draw();
	CHECK(gl_log[0].lights == 1);
	// The engine first
	OBDSceneNode *kept = s.engine->createSceneNode();
	OBDLight *last = s.engine->createLight(kept, OBDColor(1, 1, 1, 1), 1, 1, 1);
	delete o;
	s.end();
	delete last;
	delete kept;
}

static void followingParticles() {
	Scene s;
	auto near = [](glm::vec3 a, glm::vec3 b) { return glm::distance(a, b) < 1e-3; };
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDParticleSystem *p = s.engine->createParticleSystem(n, glm::vec3(1, 0, 0));
	Spy *spy = new Spy();
	p->addAffector(spy);
	CHECK(!p->getFollow());
	p->setFollow(true);
	p->createEmiter(glm::vec3(0, 2, 0), 10, OBDColor(1, 0.5, 0, 1), 5000, 0, glm::vec2(1, 1));
	p->update(500);
	// In the system, wherever it is
	n->setPosition(glm::vec3(100, 0, 0));
	n->setRotation(glm::vec3(0, 0, 90));
	n->setScale(glm::vec3(2));
	p->update(500);
	CHECK(p->getParticleAmount() == 10);
	for (int i = 0; i < 10; i++) CHECK(near(spy->last[i]->getPosition(), glm::vec3(0, 0.2 * (9 - i), 0)));

	// In the world, and back
	p->setFollow(false);
	CHECK(near(spy->last[0]->getPosition(), glm::vec3(96.4, 2, 0)) && near(spy->last[0]->getVelocity(), glm::vec3(-4, 0, 0)));
	p->setFollow(true);
	CHECK(near(spy->last[0]->getPosition(), glm::vec3(0, 1.8, 0)) && near(spy->last[0]->getStartVelocity(), glm::vec3(0, 2, 0)));

	// Without a way back
	p->setFollow(false);
	n->setScale(glm::vec3(0));
	p->setFollow(true);
	CHECK(p->getParticleAmount() == 0 && s.draw() == 0);
	delete p;
	delete n;

	TParticle t(OBDColor(1, 1, 1, 1), OBDColor(1, 1, 1, 1), 0, 0, glm::vec3(0), glm::vec3(0.001, 0, 0), glm::vec3(0, 0.002, 0), glm::vec2(1), glm::vec2(1));
	CHECK(near(t.getStartVelocity(), glm::vec3(1, 0, 0)) && near(t.getVelocity(), glm::vec3(0, 2, 0)));
	t.setVelocity(glm::vec3(3000, 0, 0));
	CHECK(near(t.getDirection(), glm::vec3(3, 0, 0)));
	s.end();
}

static void repeatedNames() {
	Scene s;
	OBDObject *o = s.engine->createObject(1, "data/repeated.obj", false);
	CHECK(o->getMeshAmount() == 4 && s.draw() == 4);
	CHECK(o->getMaterial("red")->getGLSLMaterial()->diffuseColor == glm::vec4(1, 0, 0, 1));
	ResourceOBJ *r = (ResourceOBJ*) s.engine->getResourceManager()->getResource("data/repeated.obj", true);
	std::map<std::string, int> triangles = {{"a", 1}, {"a_2", 3}, {"a_3", 2}, {"a_4", 4}};
	// This reads the file again
	for (auto &m : *r->getResource()) CHECK(m.second->name == m.first && m.second->ibo->size() == 3 * triangles.at(m.first));
	delete o;
	s.end();
}

static void withoutMaterials() {
	Scene s;
	OBDObject *o = s.engine->createObject(1, "data/nomtl.obj", true);
	CHECK(s.draw() == 2 && o->getMaterial("red")->getGLSLMaterial()->diffuseColor == glm::vec4(1));
	// Its textures are loaded when it has some, as in any other object
	ResourceMTL *mtl = (ResourceMTL*) s.engine->getResourceManager()->getResource("data/m.mtl", true);
	mtl->getResource()->at("red")->diffuseTextureMap = "data/t.png";
	o->setMaterials(mtl);
	CHECK(o->getMaterial("red")->getTexture(DIFFUSE) != nullptr && s.draw() == 2);
	o->setMaterials(nullptr);
	CHECK(o->getMaterial("red")->getTexture(DIFFUSE) == nullptr && s.draw() == 2);
	delete o;
	s.end();
}

static void materialDefaults() {
	Scene s;
	OBDMaterial *none = s.engine->createMaterial("data/unset.mtl", "plain"), *half = s.engine->createMaterial("data/dissolve.mtl", "plain");
	OBDMaterial *black = s.engine->createMaterial("data/black.mtl", "plain");
	CHECK(none->getGLSLMaterial()->ambientColor == glm::vec4(1) && none->getGLSLMaterial()->diffuseColor == glm::vec4(1));
	CHECK(none->getOpacity() == 1 && !none->isTransparent() && half->getOpacity() == 0.5 && half->isTransparent());
	CHECK(black->getGLSLMaterial()->ambientColor == glm::vec4(0, 0, 0, 1));
	delete none;
	delete half;
	delete black;
	s.end();
}

// The functions with other units do the same as the new ones
static void oldUnits() {
	Scene s;
	OBDSceneNode *n = s.engine->createSceneNode();
	OBDParticleSystem *systems[2];
	Spy *spies[2];
	for (int i = 0; i < 2; i++) {
		systems[i] = s.engine->createParticleSystem(n, glm::vec3(0));
		systems[i]->addAffector(spies[i] = new Spy());
		if (i == 0) systems[i]->createEmiter(glm::vec3(1, 2, 3), 10, OBDColor(1, 1, 1, 1), 1000, 0, glm::vec2(1));
		else systems[i]->createPointEmitter(glm::vec3(0.001, 0.002, 0.003), 10, OBDColor(1, 1, 1, 1), 1000, 0, glm::vec2(1));
		systems[i]->update(500);
	}
	CHECK(spies[0]->last.size() == 5 && spies[1]->last.size() == 5);
	for (int i = 0; i < 5; i++) CHECK(glm::distance(spies[0]->last[i]->getPosition(), spies[1]->last[i]->getPosition()) < 1e-5);
	OBDParticleEmiter e;
	e.setDirection(glm::vec3(0, 0.5, 0));
	CHECK(glm::distance(e.getVelocity(), glm::vec3(0, 500, 0)) < 1e-3 && glm::distance(e.getDirection(), glm::vec3(0, 0.5, 0)) < 1e-6);

	s.engine->setWindowSize(200, 100);
	s.draw();
	for (glm::vec3 p : {glm::vec3(0), glm::vec3(1, 0.5, -1), glm::vec3(-1, 1, 0)}) {
		glm::vec3 screen = s.engine->getScreenPositionFromWorld(p), old = s.engine->getScreenCoordinatesFromWorld(p);
		CHECK(glm::distance(s.engine->getWorldCoordinatesFromScreen(screen), p) < 0.01);
		CHECK(std::abs(screen.y + old.y - 100) < 1e-3 && screen.x == old.x);
	}
	// What is higher in the world is nearer the top
	CHECK(s.engine->getScreenPositionFromWorld(glm::vec3(0, 1, 0)).y < s.engine->getScreenPositionFromWorld(glm::vec3(0)).y);
	for (OBDParticleSystem *p : systems) delete p;
	delete n;
	s.end();
}

// The entities with their own program use it in any node, and the rest goes on with the one it had
static void ownPrograms() {
	Scene s;
	std::vector<unsigned> own;
	std::vector<OBDShaderProgram*> programs;
	for (std::string name : {"bar", "image", "video", "sky", "fire"}) {
		programs.push_back(s.engine->createShaderProgram(name, VERTEX, FRAGMENT));
		own.push_back(programs.back()->getShaderProgram());
	}
	const unsigned normal = s.engine->getRegisteredShaderProgram("default")->getShaderProgram();
	OBDSceneNode *first = s.engine->createSceneNode(), *n = s.engine->createSceneNode(), *last = s.engine->createSceneNode();
	OBDObject *before = s.engine->createObject(first, 1, "data/cube.obj", true), *after = s.engine->createObject(last, 2, "data/m.obj", true);
	OBDSkybox *sky = s.engine->createSkybox(n, programs[3], std::vector<std::string>(6, "data/t.png"));
	OBDBillboard *bar = s.engine->createBillboard(n, programs[0], glm::vec3(0), glm::vec2(1));
	OBDParticleSystem *fire = s.engine->createParticleSystem(n, programs[4], glm::vec3(1));
	fire->createEmiter(glm::vec3(0, 1, 0), 10);
	fire->update(1000);
	OBDImage *image = s.engine->createImage(n, programs[1], "data/t.png");
	OBDVideo *video = s.engine->createVideo(n, programs[2], "video");
	s.engine->setFrustumCulling(false);
	for (bool sorting : {true, false}) {
		s.engine->setMeshSorting(sorting);
		for (int frame = 0; frame < 2; frame++) {
			CHECK(s.draw() == 9);
			std::vector<unsigned> expected = {normal, normal, own[3], own[0], own[4], own[1], own[2], normal, normal}, used;
			for (int i = 0; i < 9; i++) used.push_back(gl_log[i].program);
			std::sort(used.begin() + 3, used.begin() + 5);
			std::sort(expected.begin() + 3, expected.begin() + 5);
			CHECK(used == expected && gl_log[0].lights == 1 && gl_log[8].lights == 1);
		}
	}
	s.engine->setMeshSorting(true);

	// In a node that already has the program there is nothing else to do
	OBDSceneNode *right = s.engine->createShaderedSceneNode("right", VERTEX, FRAGMENT);
	n->setActive(false);
	OBDImage *inside = s.engine->createImage(right, s.engine->getRegisteredShaderProgram("right"), "data/t.png");
	CHECK(s.draw() == 5);
	const int uses = gl_program_uses;
	inside->setActive(false);
	CHECK(s.draw() == 4 && gl_program_uses == uses);
	delete inside;
	delete right;
	delete video;
	delete image;
	delete fire;
	delete bar;
	delete sky;
	delete before;
	delete after;
	for (OBDSceneNode *node : {first, n, last}) delete node;
	s.end();
}

static void selectionTerrain() {
	Scene s;
	OBDTerrain *t = s.engine->createTerrain("data/wide.png", 1, 3, 1);
	OBDObject *over = s.engine->createObject(1, "data/cube.obj", false), *under = s.engine->createObject(2, "data/cube.obj", false);
	OBDLine line;
	line.start = glm::vec3(8.3, 60, 7.4);
	line.end = glm::vec3(8.3, -60, 7.4);
	glm::vec3 ground;
	CHECK(t->getRayCollision(line, ground));
	over->setPosition(ground + glm::vec3(0, 10, 0));
	under->setPosition(ground - glm::vec3(0, 10, 0));
	CHECK(s.engine->getCollisions(line) == (std::vector<OBDSelectable*>{over, under}));
	t->setID(9);
	CHECK(s.engine->getCollisions(line) == (std::vector<OBDSelectable*>{over, t, under}));
	CHECK(s.engine->getDefaultLayer()->getCollisionID(line) == (std::vector<u32>{1, 9, 2}));
	std::swap(line.start, line.end);
	CHECK(s.engine->getCollisions(line) == (std::vector<OBDSelectable*>{under, t, over}));

	// Inside the box, but over the ground
	const aabb::AABB box = t->getBoundingBox();
	int inside = 0;
	for (int i = 0; i < 100; i++) {
		line.start = glm::vec3(1.3 + 0.37 * i, 60, 1.2 + (i * 7 % 17));
		line.end = line.start - glm::vec3(0, 120, 0);
		CHECK(t->getRayCollision(line, ground) && ground.y > box.lowerBound[1] - 1e-3 && ground.y < box.upperBound[1] + 1e-3);
		line.end = ground + glm::vec3(0, 0.05, 0);
		f32 distance;
		CHECK(!t->isTouched(line, distance));
		inside += line.end.y < box.upperBound[1];
	}
	CHECK(inside > 20);
	t->setActive(false);
	line.end = ground - glm::vec3(0, 1, 0);
	CHECK(s.engine->getCollisions(line).empty());
	delete over;
	delete under;
	delete t;
	s.end();
}

static void paths() {
	std::vector<std::pair<std::string, std::string>> all = {
		{"a.b", "a.b"}, {"./a", "a"}, {"a//b", "a/b"}, {"a/../b", "b"}, {"a/b/../../c", "c"}, {"a/./b/", "a/b"}, {"../a", "../a"},
		{"a/../../b", "../b"}, {"../../a", "../../a"}, {"/../a", "/a"}, {"//a/b", "/a/b"}, {"..a/b", "..a/b"}, {"", ""},
	};
	for (auto &p : all) CHECK(ResourceManager::normalize(p.first) == p.second);

	Scene s;
	ResourceManager &m = *s.engine->getResourceManager();
	std::shared_ptr<void> reserved = m.reserve("data/../data/t.png");
	m.loadResource("data//t.png", false);
	for (int i = 0; i < 2000 && !m.getLoadedResource("./data/t.png"); i++) {
		m.Update();
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	Resource *r = m.getLoadedResource("data/t.png");
	CHECK(r && m.getResource("data/../data/./t.png", true) == r && !m.releaseResource("data/t.png"));
	reserved.reset();
	CHECK(m.releaseResource("data/x/../t.png") && !m.getLoadedResource("data/t.png"));
	s.end();
}

static void shaderKinds() {
	ResourceManager m;
	auto kind = [&](const char *path) { return ((ResourceGLSL*) m.getResource(path, true))->getShaderType(); };
	CHECK(kind(VERTEX) != kind(FRAGMENT));
	CHECK(kind("data/vertex_shaders/fragment.glsl") == kind(FRAGMENT) && kind("data/vertex/main.glsl") == kind(VERTEX));
	CHECK(std::string(m.getResource("data/vertex/main.glsl", true)->getIdentifier()) == "data/vertex/main.glsl");
}

static void wrongNames() {
	Scene s;
	CHECK(fails([&]() { s.engine->getRegisteredShaderProgram("none"); }));
	const GLuint current = TEntity::cache.getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID);
	CHECK(fails([&]() { s.engine->setCurrentShaderProgram("none"); }));
	CHECK(TEntity::cache.getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID) == current);
	OBDAnimation *a = s.engine->createAnimation({"data/m.obj", "data/m.obj"}, "data/m.mtl", false);
	for (int i : {-1, 2}) CHECK(fails([&]() { a->setCurrentFrame(i); }));
	CHECK(a->getCurrentFrame() == 0 && s.draw() == 1);
	OBDAnimation *empty = s.engine->createAnimation({}, "data/m.mtl", false);
	empty->setActive(false);
	empty->setActive(true);
	empty->updateFrame();
	empty->update(1000);
	CHECK(s.draw() == 1);
	delete a;
	delete empty;
	s.end();
}

static void failedLoads() {
	ResourceManager m;
	for (int i = 0; i < 2; i++) {
		bool thrown = false;
		try { m.getResource("data/bad.json", true); } catch (std::exception&) { thrown = true; }
		CHECK(thrown);
	}
	m.loadResource("data/bad.json", false);
	bool thrown = false;
	for (int i = 0; i < 1000 && !thrown; i++) {
		try { m.Update(); } catch (std::exception&) { thrown = true; }
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	CHECK(thrown);
}

// ---------------------------------------------------------------------------------------------------

int main(int argc, char **argv) {
	std::map<std::string, void (*)()> tests = {
		{"nodes", nodes}, {"childFirst", childFirst}, {"parentFirst", parentFirst}, {"engineFirst", engineFirst},
		{"entities", entities}, {"animation", animation}, {"terrain", terrain}, {"particles", particles}, {"video", video},
		{"terrainHeights", terrainHeights}, {"terrainRays", terrainRays}, {"terrainSteps", terrainSteps}, {"terrainLines", terrainLines}, {"movedTerrain", movedTerrain}, {"terrainBorders", terrainBorders}, {"transformations", transformations}, {"newCamera", newCamera}, {"hierarchy", hierarchy},
		{"shaderWarnings", shaderWarnings}, {"sharedMaterials", sharedMaterials}, {"materials", materials}, {"meshesPerMaterial", meshesPerMaterial}, {"textures", textures}, {"imageChannels", imageChannels},
		{"openglObjects", openglObjects}, {"resourcesDieWithEngine", resourcesDieWithEngine}, {"programs", programs}, {"repeatedPrograms", repeatedPrograms},
		{"lights", lights}, {"lightsInOtherPrograms", lightsInOtherPrograms}, {"materialUploads", materialUploads}, {"frustumBoxes", frustumBoxes}, {"culling", culling}, {"instancing", instancing}, {"programKinds", programKinds}, {"matrices", matrices}, {"sorting", sorting}, {"sortingLimits", sortingLimits}, {"asyncLoads", asyncLoads}, {"asyncTextures", asyncTextures}, {"failedLoads", failedLoads},
		{"selection", selection}, {"selectionBelow", selectionBelow}, {"windowSize", windowSize}, {"videoSpeed", videoSpeed}, {"animationSpeed", animationSpeed}, {"lightCapacity", lightCapacity}, {"transparentOrder", transparentOrder}, {"released", released}, {"mixedOrder", mixedOrder}, {"pixels", pixels}, {"geometry", geometry}, {"opacity", opacity}, {"selectionShaded", selectionShaded}, {"selectionMoved", selectionMoved}, {"selectionRandom", selectionRandom}, {"selectionAnimation", selectionAnimation}, {"manyLoads", manyLoads}, {"replacedTextures", replacedTextures}, {"spots", spots}, {"registered", registered}, {"end", end}, {"errors", errors}, {"particleLife", particleLife}, {"particleAffectors", particleAffectors},
		{"materialNames", materialNames}, {"shaderKinds", shaderKinds}, {"repeatedNames", repeatedNames}, {"brokenFiles", brokenFiles}, {"videoPlace", videoPlace}, {"followingParticles", followingParticles}, {"attachedLights", attachedLights}, {"windowsFiles", windowsFiles}, {"textureNames", textureNames}, {"withoutMaterials", withoutMaterials}, {"paths", paths}, {"ownPrograms", ownPrograms}, {"selectionTerrain", selectionTerrain}, {"oldUnits", oldUnits}, {"materialDefaults", materialDefaults}, {"wrongNames", wrongNames},
	};
	if (argc != 2) return 2;
	if (std::string(argv[1]) == "--list") {
		for (auto &t : tests) printf("%s\n", t.first.c_str());
		return 0;
	}
	if (!tests.count(argv[1])) return 2;

	START();
	tests[argv[1]]();
	for (int kind = 0; kind < LIVE_KINDS; kind++) CHECK(gl_live(kind) == 0);
	CHECK(gl_errors == 0);
	PASS();
}
