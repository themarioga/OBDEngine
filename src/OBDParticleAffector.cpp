#include "OBDParticleAffector.h"

OBDParticleAffector::OBDParticleAffector() {
    enabled = true;
}

OBDParticleAffector::~OBDParticleAffector() {

}

bool OBDParticleAffector::getEnabled() {
    return enabled;
}

void OBDParticleAffector::setEnabled(bool newEnabled) {
    enabled = newEnabled;
}

f32 OBDParticleAffector::getSeconds(TParticle *p, i32 now, i32 lastCall) {
    return std::max(now - std::max(lastCall, p->getStartTime()), 0) / 1000.0f;
}

OBDGravityAffector::OBDGravityAffector(glm::vec3 a) : acceleration(a) {

}

void OBDGravityAffector::affect(i32 now, i32 lastCall, const std::vector<TParticle*> &particles) {
    for (size_t i = 0; i < particles.size(); i++) {
        // The direction is in units per millisecond
        particles[i]->setDirection(particles[i]->getDirection() + acceleration * getSeconds(particles[i], now, lastCall) / 1000.0f);
    }
}

OBDAttractAffector::OBDAttractAffector(glm::vec3 p, f32 s) : point(p), speed(s) {

}

void OBDAttractAffector::affect(i32 now, i32 lastCall, const std::vector<TParticle*> &particles) {
    for (size_t i = 0; i < particles.size(); i++) {
        const glm::vec3 way = point - particles[i]->getPosition();
        const f32 distance = glm::length(way);
        if (distance == 0) continue;
        // Without going past the point
        const f32 step = std::min(speed * getSeconds(particles[i], now, lastCall), distance);
        particles[i]->setPosition(particles[i]->getPosition() + way / distance * step);
    }
}

OBDRotateAffector::OBDRotateAffector(glm::vec3 p, glm::vec3 s) : pivot(p), speed(s) {

}

void OBDRotateAffector::affect(i32 now, i32 lastCall, const std::vector<TParticle*> &particles) {
    for (size_t i = 0; i < particles.size(); i++) {
        const glm::vec3 angles = glm::radians(speed * getSeconds(particles[i], now, lastCall));
        glm::mat4 m = glm::rotate(glm::mat4(1.0f), angles.x, glm::vec3(1, 0, 0));
        m = glm::rotate(m, angles.y, glm::vec3(0, 1, 0));
        m = glm::rotate(m, angles.z, glm::vec3(0, 0, 1));
        particles[i]->setPosition(pivot + glm::mat3(m) * (particles[i]->getPosition() - pivot));
    }
}

OBDScaleAffector::OBDScaleAffector(glm::vec2 s) : endSize(s) {

}

void OBDScaleAffector::affect(i32 now, i32 lastCall, const std::vector<TParticle*> &particles) {
    for (size_t i = 0; i < particles.size(); i++) {
        const i32 start = particles[i]->getStartTime(), end = particles[i]->getEndTime();
        particles[i]->setSize(glm::mix(particles[i]->getStartSize(), endSize, (f32) (now - start) / std::max(end - start, 1)));
    }
}

OBDFadeOutAffector::OBDFadeOutAffector(i32 t) : fadeTime(t), keepColor(true) {

}

OBDFadeOutAffector::OBDFadeOutAffector(i32 t, OBDColor c) : fadeTime(t), keepColor(false), endColor(c) {

}

void OBDFadeOutAffector::affect(i32 now, i32 lastCall, const std::vector<TParticle*> &particles) {
    for (size_t i = 0; i < particles.size(); i++) {
        const i32 left = particles[i]->getEndTime() - now;
        if (left >= fadeTime) continue;
        const glm::vec4 start = particles[i]->getStartColor().getRGBA();
        const glm::vec4 end = keepColor ? glm::vec4(glm::vec3(start), 0) : endColor.getRGBA();
        particles[i]->setColor(OBDColor(glm::mix(end, start, (f32) left / fadeTime)));
    }
}
