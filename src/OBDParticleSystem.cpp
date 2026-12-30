#include "OBDParticleSystem.h"
#include "Graphics/TParticleSystem.h"

OBDParticleSystem::OBDParticleSystem(OBDSceneNode* parent, glm::vec3 pos) : OBDParticleSystem(parent, nullptr, pos) {
}

OBDParticleSystem::OBDParticleSystem(OBDSceneNode* parent, OBDShaderProgram *program, glm::vec3 pos) : OBDEntity(parent) {
    particleSystemNode = new TNode(new TParticleSystem(program != nullptr ? program->getShaderProgram() : 0), scaleNode);
    setPosition(pos);
    emiter = nullptr;
    time = 0;
    lastUpdate = 0;
}

OBDParticleSystem::~OBDParticleSystem() {
    for (i32 i = 0; i < affectors.size(); i++) {
        delete affectors[i];
    }
    affectors.clear();
    delete emiter;
    emiter = nullptr;
    delete particleSystemNode;
    particleSystemNode = nullptr;
}

void OBDParticleSystem::setEmiter(OBDParticleEmiter* newEmiter) {
    if (emiter != newEmiter) delete emiter;
    emiter = newEmiter;
}

void OBDParticleSystem::addAffector(OBDParticleAffector* newAffector) {
    affectors.push_back(newAffector);
}

void OBDParticleSystem::clearAffectors() {
    for (i32 i = 0; i < affectors.size(); i++) {
        delete affectors[i];
    }
    affectors.clear();
}

void OBDParticleSystem::createPointEmitter(glm::vec3 direction, i32 particlesPerSecond, OBDColor startColor, i32 lifeTime, i32 maxAngleDegrees, glm::vec2 startSize) {
    createEmiter(direction * 1000.0f, particlesPerSecond, startColor, lifeTime, maxAngleDegrees, startSize);
}

void OBDParticleSystem::createEmiter(glm::vec3 velocity, i32 particlesPerSecond, OBDColor startColor, i32 lifeTime, i32 maxAngleDegrees, glm::vec2 startSize) {
    OBDParticleEmiter *e = new OBDParticleEmiter();
    OBDColor *color = new OBDColor(startColor);
    e -> setVelocity(velocity);
    e -> setMinParticlesPerSecond(particlesPerSecond);
    e -> setMaxParticlesPerSecond(particlesPerSecond);
    e -> setMinStartColor(color);
    e -> setMaxStartColor(color);
    e -> setMinLifeTime(lifeTime);
    e -> setMaxLifeTime(lifeTime);
    e -> setMaxAngle(maxAngleDegrees);
    e -> setMinStartSize(startSize);
    e -> setMaxStartSize(startSize);
    setEmiter(e);
}

void OBDParticleSystem::update(f32 milliseconds) {
    if (milliseconds > 0) time += milliseconds;
    const i32 now = (i32) time;
    if (now == lastUpdate) return;
    std::vector<TParticle*> &particles = ((TParticleSystem*)(particleSystemNode -> getEntity())) -> getParticles();

    if (emiter != nullptr) {
        const size_t old = particles.size();
        emiter -> emit(now, lastUpdate, particles);
        const glm::mat4 world = getWorldMatrix();
        for (size_t i = old; i < particles.size(); i++) {
            TParticle *p = particles[i];
            p -> setPosition(glm::vec3(world * glm::vec4(p -> getPosition(), 1)));
            p -> setStartDirection(glm::mat3(world) * p -> getStartDirection());
            p -> setDirection(glm::mat3(world) * p -> getDirection());
        }
    }

    particles.erase(std::remove_if(particles.begin(), particles.end(), [now](TParticle *p) {
        if (p -> getEndTime() > now) return false;
        delete p;
        return true;
    }), particles.end());

    for (size_t i = 0; i < affectors.size(); i++) {
        if (affectors[i] -> getEnabled()) affectors[i] -> affect(now, lastUpdate, particles);
    }

    for (size_t i = 0; i < particles.size(); i++) {
        // The new ones may have been born after the last update
        const i32 elapsed = now - std::max(lastUpdate, particles[i] -> getStartTime());
        particles[i] -> setPosition(particles[i] -> getPosition() + particles[i] -> getDirection() * (f32) elapsed);
    }
    lastUpdate = now;
}

u32 OBDParticleSystem::getParticleAmount() {
    return ((TParticleSystem*)(particleSystemNode -> getEntity())) -> getParticles().size();
}
