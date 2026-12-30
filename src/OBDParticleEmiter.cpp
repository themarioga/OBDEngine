#include "OBDParticleEmiter.h"

OBDParticleEmiter::OBDParticleEmiter() {
    // Each emitter has its own sequence, the same one in every execution
    static u32 emitters = 0;
    generator.seed(++emitters);
    pending = 0;

    type = ParticleEmiterType::Point;
    active = true;

    velocity = glm::vec3(0);
    maxStartSize = glm::vec2(0);
    minStartSize = glm::vec2(0);
    maxAngle = 0;
    maxLifeTime = 0;
    minLifeTime = 0;
    maxParticlesPerSecond = 0;
    minParticlesPerSecond = 0;
    maxStartColor = nullptr;
    minStartColor = nullptr;
}

OBDParticleEmiter::~OBDParticleEmiter() {
    // Both can be the same color
    if (minStartColor != maxStartColor) delete minStartColor;
    delete maxStartColor;
}

f32 OBDParticleEmiter::random(f32 min, f32 max) {
    return min + (max - min) * ((f32) generator() / (f32) std::mt19937::max());
}

void OBDParticleEmiter::emit(i32 now, i32 lastCall, std::vector<TParticle*> &particles) {
    // After a long pause, the oldest ones would already be dead
    const i32 elapsed = std::min(now - lastCall, std::max(minLifeTime, maxLifeTime));
    const f32 perSecond = random(minParticlesPerSecond, maxParticlesPerSecond);
    if (!active || elapsed <= 0 || perSecond <= 0) return;

    pending += perSecond * elapsed / 1000;
    const i32 amount = pending;
    pending -= amount;

    // Two vectors perpendicular to the direction, to move away from it
    const glm::vec3 direction = velocity / 1000.0f; // TParticle uses milliseconds
    const f32 speed = glm::length(direction);
    const glm::vec3 forward = speed > 0 ? direction / speed : glm::vec3(0, 1, 0);
    const glm::vec3 side = glm::normalize(glm::cross(forward, std::abs(forward.x) < 0.9f ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0)));
    const glm::vec3 other = glm::cross(forward, side);

    const glm::vec4 white(1);
    const glm::vec4 maxColor = maxStartColor ? maxStartColor->getRGBA() : minStartColor ? minStartColor->getRGBA() : white;
    const glm::vec4 minColor = minStartColor ? minStartColor->getRGBA() : maxColor;

    for (i32 i = 0; i < amount; i++) {
        // Spread over the elapsed time instead of all at once
        const i32 start = now - elapsed + (i32) ((double) elapsed * (i + 1) / amount);
        const i32 end = start + (i32) random(minLifeTime, maxLifeTime);
        const f32 angle = glm::radians((f32) maxAngle) * std::sqrt(random(0, 1)), around = random(0, glm::radians(360.0f));
        const glm::vec3 d = speed * (std::cos(angle) * forward + std::sin(angle) * (std::cos(around) * side + std::sin(around) * other));
        const glm::vec2 size = glm::mix(minStartSize, maxStartSize, random(0, 1));
        const OBDColor color(glm::mix(minColor, maxColor, random(0, 1)));
        particles.push_back(new TParticle(color, color, end, start, glm::vec3(0), d, d, size, size));
    }
}

ParticleEmiterType OBDParticleEmiter::getType() {
    return type;
}

glm::vec3 OBDParticleEmiter::getVelocity() {
    return velocity;
}

glm::vec3 OBDParticleEmiter::getDirection() {
    return velocity / 1000.0f;
}

glm::vec2 OBDParticleEmiter::getMaxStartSize() {
    return maxStartSize;
}

glm::vec2 OBDParticleEmiter::getMinStartSize() {
    return minStartSize;
}

i32 OBDParticleEmiter::getMaxAngle() {
    return maxAngle;
}

i32 OBDParticleEmiter::getMaxLifeTime() {
    return maxLifeTime;
}

i32 OBDParticleEmiter::getMinLifeTime() {
    return minLifeTime;
}

i32 OBDParticleEmiter::getMaxParticlesPerSecond() {
    return maxParticlesPerSecond;
}

i32 OBDParticleEmiter::getMinParticlesPerSecond() {
    return minParticlesPerSecond;
}

OBDColor* OBDParticleEmiter::getMaxStartColor() {
    return maxStartColor;
}

OBDColor* OBDParticleEmiter::getMinStartColor() {
    return minStartColor;
}

void OBDParticleEmiter::setVelocity(glm::vec3 newVelocity) {
    velocity = newVelocity;
}

void OBDParticleEmiter::setDirection(glm::vec3 newDirection) {
    velocity = newDirection * 1000.0f;
}

void OBDParticleEmiter::setMaxStartSize(glm::vec2 newMaxStartSize) {
    maxStartSize = newMaxStartSize;
}

void OBDParticleEmiter::setMinStartSize(glm::vec2 newMinStartSize) {
    minStartSize = newMinStartSize;
}

void OBDParticleEmiter::setMaxAngle(i32 newMaxAngle) {
    maxAngle = newMaxAngle;
}

void OBDParticleEmiter::setMaxLifeTime(i32 newMaxLifeTime) {
    maxLifeTime = newMaxLifeTime;
}

void OBDParticleEmiter::setMinLifeTime(i32 newMinLifeTime) {
    minLifeTime = newMinLifeTime;
}

void OBDParticleEmiter::setMaxParticlesPerSecond(i32 newMaxParticlesPerSecond) {
    maxParticlesPerSecond = newMaxParticlesPerSecond;
}

void OBDParticleEmiter::setMinParticlesPerSecond(i32 newMinParticlesPerSecond) {
    minParticlesPerSecond = newMinParticlesPerSecond;
}

void OBDParticleEmiter::setMaxStartColor(OBDColor* newMaxStartColor) {
    if (maxStartColor != newMaxStartColor && maxStartColor != minStartColor) delete maxStartColor;
    maxStartColor = newMaxStartColor;
}

void OBDParticleEmiter::setMinStartColor(OBDColor* newMinStartColor) {
    if (minStartColor != newMinStartColor && minStartColor != maxStartColor) delete minStartColor;
    minStartColor = newMinStartColor;
}

void OBDParticleEmiter::setActive(bool newActive) {
    active = newActive;
}