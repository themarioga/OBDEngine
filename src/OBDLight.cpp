#include "OBDLight.h"

OBDLight::OBDLight(OBDSceneNode* parent, OBDColor color, f32 intensity, f32 ambient, f32 attenuation) {
    lightNode = new TNode(new TLight(color, intensity, ambient, attenuation));
    parent->addChild(lightNode);

    anchor = new TNode();
    parent->addChild(anchor);
    getLightEntity()->setAnchor(anchor);
}

OBDLight::~OBDLight() {
    delete lightNode;
    lightNode = nullptr;
    delete anchor;
    anchor = nullptr;
}

void OBDLight::setColor(OBDColor color, f32 intensity) {
    TLight* l = (TLight*) lightNode -> getEntity();
    l -> setColor(color, intensity);
}

void OBDLight::setAmbientCoeficient(f32 am) {
    TLight* l = (TLight*) lightNode -> getEntity();
	l -> setAmbientCoeficient(am);
}

void OBDLight::setAttenuationCoeficient(f32 at) {
    TLight* l = (TLight*) lightNode -> getEntity();
	l -> setAttenuationCoeficient(at);
}

void OBDLight::setActive(bool active) {
    lightNode -> setActive(active);
    TLight* l = (TLight*) lightNode -> getEntity();
    l -> setActive(active);
}

bool OBDLight::getActive() {
    return lightNode -> getActive();
}

void OBDLight::setPosition(glm::vec3 p) {
    TLight* l = (TLight*) lightNode -> getEntity();
    l -> setPosition(p);
}

glm::vec3 OBDLight::getPosition() {
    TLight* l = (TLight*) lightNode -> getEntity();
    return l -> getPosition();
}

TLight* OBDLight::getLightEntity() {
    return (TLight*) lightNode -> getEntity();
}

TNode *OBDLight::getFirstNode() {
    return lightNode;
}

void OBDLight::setType(i32 t) {
    TLight* l = (TLight*) lightNode -> getEntity();
    l -> setType((OBDEnums::LightTypes)t);
}

void OBDLight::setDirection(glm::vec3 direction) {
    getLightEntity() -> setDirection(direction);
}

glm::vec3 OBDLight::getDirection() {
    return getLightEntity() -> getDirection();
}

void OBDLight::setAngle(f32 angle) {
    setAngle(angle, 0.8f * angle);
}

void OBDLight::setAngle(f32 angle, f32 inner) {
    getLightEntity() -> setAngle(angle, inner);
}
