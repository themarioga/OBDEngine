#include "TParticleSystem.h"

TParticleSystem::TParticleSystem() : TEntity() {

}

TParticleSystem::~TParticleSystem() {
    setParticles(std::vector<TParticle*>());
}

void TParticleSystem::beginDraw() {

}

void TParticleSystem::endDraw() {
    
}

void TParticleSystem::setParticles(std::vector<TParticle*> newParticles) {
    // The particles belong to the system: delete the ones that are no longer used
    for (std::vector<TParticle*>::iterator it = particles.begin(); it != particles.end(); ++it) {
        if (std::find(newParticles.begin(), newParticles.end(), *it) == newParticles.end()) delete *it;
    }
    particles = newParticles;
}

std::vector<TParticle*> TParticleSystem::getParticles() {
    return particles;
}