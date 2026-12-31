// Fire, a fountain, snow and an aura, made of particles.
#include "example.h"

// An affector changes the particles in each update. The engine has some, and this one is our own:
// a wind that changes with the time
struct Wind : OBDParticleAffector {
	void affect(i32 now, i32 lastCall, const std::vector<TParticle*> &particles) {
		f32 speed = 0.8 * std::sin(now / 1500.0); // Units per second
		for (TParticle *p : particles) p->setPosition(p->getPosition() + glm::vec3(speed * getSeconds(p, now, lastCall), 0, 0));
	}
};

int main() {
	Example example("Particles", "SPACE: open or close the fountain");
	OBDEngine *engine = example.engine;
	OBDLight *light = example.createLight();
	example.look(glm::vec3(0, 4, 13), glm::vec3(0, 2, 0));

	OBDObject *cube = engine->createObject(1, "data/cube.obj", true);

	// They need their own shader. Everything else is drawn before, so they are created in the last node
	OBDSceneNode *node = engine->createShaderedSceneNode("particles", SHADERS "vertexShaderParticles.glsl", SHADERS "fragmentShaderParticles.glsl");

	// The simplest emitter: every particle is born with the same values. The velocity is in units per
	// second, and the life in milliseconds
	OBDParticleSystem *fire = engine->createParticleSystem(node, glm::vec3(-4, 0, 0));
	fire->createEmiter(glm::vec3(0, 2, 0), 150, OBDColor(1, 0.7, 0.2, 0.5), 1300, 20, glm::vec2(1.1, 1.1));
	// From yellow to a red that is not seen, and smaller and smaller
	fire->addAffector(new OBDFadeOutAffector(1300, OBDColor(0.9, 0.1, 0, 0)));
	fire->addAffector(new OBDScaleAffector(glm::vec2(0.3, 0.3)));

	// With all the options: each value is between a minimum and a maximum
	OBDParticleEmiter *jet = new OBDParticleEmiter();
	jet->setVelocity(glm::vec3(0, 7.5, 0));
	jet->setMaxAngle(12);
	jet->setMinParticlesPerSecond(300);
	jet->setMaxParticlesPerSecond(400);
	jet->setMinLifeTime(1400);
	jet->setMaxLifeTime(1700);
	jet->setMinStartSize(glm::vec2(0.1, 0.1));
	jet->setMaxStartSize(glm::vec2(0.25, 0.25));
	jet->setMinStartColor(new OBDColor(0.2, 0.5, 1, 0.8));
	jet->setMaxStartColor(new OBDColor(0.8, 0.95, 1, 0.8));
	OBDParticleSystem *fountain = engine->createParticleSystem(node, glm::vec3(4, 0, 0));
	fountain->setEmiter(jet);
	fountain->addAffector(new OBDGravityAffector(glm::vec3(0, -9.8, 0)));
	fountain->addAffector(new OBDFadeOutAffector(300));

	// Many flakes from a point that jumps. The ones that already exist do not move with it
	OBDParticleSystem *snow = engine->createParticleSystem(node, glm::vec3(0, 7, 0));
	snow->createEmiter(glm::vec3(0, -1.5, 0), 60, OBDColor(1, 1, 1, 0.9), 6000, 25, glm::vec2(0.12, 0.12));
	snow->addAffector(new Wind());

	// These ones follow the system, so they are always around the cube. With 180 degrees they go everywhere
	OBDParticleSystem *aura = engine->createParticleSystem(node, glm::vec3(0));
	aura->setFollow(true);
	aura->createEmiter(glm::vec3(0, 2.4, 0), 150, OBDColor(0.7, 0.4, 1, 0.8), 1000, 180, glm::vec2(0.25, 0.25));
	aura->addAffector(new OBDFadeOutAffector(400));

	bool open = true;
	while (example.running()) {
		snow->setPosition(glm::vec3(std::rand() % 1600 / 100.0 - 8, 7, std::rand() % 600 / 100.0 - 3));

		// Without emitting, the particles that already exist finish their life
		if (example.pressed(GLFW_KEY_SPACE)) jet->setActive(open = !open);

		glm::vec3 position(1.5 * std::sin(example.time), 0, -1);
		cube->setPosition(position);
		aura->setPosition(position);

		// They only move here, so they stop if it is not called
		for (OBDParticleSystem *p : {fire, fountain, snow, aura}) p->update(1000 * example.delta);
		example.draw();
	}

	// Each system deletes its emitter and its affectors
	delete aura;
	delete snow;
	delete fountain;
	delete fire;
	delete node;
	delete cube;
	delete light;
}
