#include "TLight.h"
#include "TNode.h"

TLight::TLight(OBDColor c, f32 i, f32 am, f32 at) : TEntity() {
    components = glslLight();
    setType(OBDEnums::LightTypes::LIGHT_POINT);

    setColor(c, i);
    setAmbientCoeficient(am);
    setAttenuationCoeficient(at);
    setPosition(glm::vec3(0,0,0));
    spot = glm::vec4(0, -1, 0, 0);
    setAngle(30, 24);

    aimed = false;
    anchor = nullptr;
    active = true;
}

TLight::~TLight() {
}

void TLight::beginDraw() {
    if (active && (anchor == nullptr || anchor->isVisible())) {
        glslLight light = components;
        glm::vec4 cone = spot;
        const bool directional = components.type == OBDEnums::LightTypes::LIGHT_DIRECTIONAL;
        if (directional && aimed) light.position = glm::vec4(glm::vec3(spot), 1);
        if (anchor != nullptr) {
            const glm::mat4 world = anchor->getWorldMatrix();
            // A direction turns with the node, but it does not move
            light.position = directional ? glm::vec4(glm::mat3(world) * glm::vec3(light.position), 1) : world * light.position;
            const glm::vec3 direction = glm::mat3(world) * glm::vec3(spot);
            if (glm::length(direction) > 0) cone = glm::vec4(glm::normalize(direction), spot.w);
        }
        // The meshes visited before do not receive this light
        cache.flushAll();
        // Uploaded all at once before they are needed: see TCache::uploadLights
        cache.addLight(light, cone);
    }
}

void TLight::endDraw() {
}
        
void TLight::setColor(OBDColor c, f32 i) {
	glm::vec3 o = c.getRGB() * (f32)i;
    components.intensity = glm::vec4(o, 1);
}

void TLight::setAmbientCoeficient(f32 c) {
	components.ambientCoeficient = c;
}

void TLight::setAttenuationCoeficient(f32 c) {
	components.attenuationCoeficient = c;
}

void TLight::setActive(bool a) {
    active = a;
}

void TLight::setPosition(glm::vec3 p) {
    components.position = glm::vec4(p, 1);
}

glm::vec3 TLight::getPosition() {
    return components.position;
}

void TLight::setDirection(glm::vec3 d) {
    if (!(glm::length(d) > 0)) return;
    spot = glm::vec4(glm::normalize(d), spot.w);
    aimed = true;
}

glm::vec3 TLight::getDirection() {
    return glm::vec3(spot);
}

void TLight::setAnchor(TNode *node) {
    anchor = node;
}

void TLight::setAngle(f32 angle, f32 inner) {
    spot.w = std::cos(glm::radians(angle));
    // The shader needs some distance between both
    components.innerCosine = std::max(std::cos(glm::radians(inner)), spot.w + 0.0001f);
}

void TLight::setType(OBDEnums::LightTypes newType) {
    components.type = (i32)newType;
}