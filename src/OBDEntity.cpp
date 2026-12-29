#include "OBDEntity.h"
#include "OBDSceneNode.h"

OBDEntity::OBDEntity() {
	node_position = glm::vec3(0);
	node_rotation = glm::vec3(0);
	node_scale = glm::vec3(1);

	parent_model_matrix = glm::mat4(1.0f);
	model_matrix = glm::mat4(1.0f);
	inverse_model_matrix = glm::mat4(1.0f);

	translationNode = new TNode(new TTransform());
	rotationNode = new TNode(new TTransform(), translationNode);
	scaleNode = new TNode(new TTransform(), rotationNode);

	parent = nullptr;

	refreshModelMatrix(parent_model_matrix);
}

OBDEntity::OBDEntity(OBDSceneNode *p) {
	node_position = glm::vec3(0);
	node_rotation = glm::vec3(0);
	node_scale = glm::vec3(1);

	parent_model_matrix = glm::mat4(1.0f);
	model_matrix = glm::mat4(1.0f);
	inverse_model_matrix = glm::mat4(1.0f);

	translationNode = new TNode(new TTransform());
	rotationNode = new TNode(new TTransform(), translationNode);
	scaleNode = new TNode(new TTransform(), rotationNode);

	parent = p;
    p -> registerDependent(this);
    p -> addChild(this);

	refreshModelMatrix(parent_model_matrix);
}

OBDEntity::~OBDEntity() {
	if (parent != nullptr) parent -> unregisterDependent(this);
	parent = nullptr;

	delete scaleNode;
	delete rotationNode;
	delete translationNode;
	scaleNode = nullptr;
	translationNode = nullptr;
	rotationNode = nullptr;
}

void OBDEntity::refreshModelMatrix(glm::mat4 parent) {
	parent_model_matrix = parent;
	TTransform* t = (TTransform*) translationNode -> getEntity();
	TTransform* r = (TTransform*) rotationNode -> getEntity();
	TTransform* s = (TTransform*) scaleNode -> getEntity();
	model_matrix = parent * t->getMatrix() * r->getMatrix() * s->getMatrix();
	inverse_model_matrix = glm::inverse(model_matrix);
}

void OBDEntity::refreshBoundingBox() {
}

glm::mat4 OBDEntity::getWorldMatrix() {
	glm::mat4 world(1.0f);
	for (TNode *n = getLastNode(); n != nullptr; n = n->getParent()) {
		TTransform *t = dynamic_cast<TTransform*>(n->getEntity());
		if (t != nullptr) world = t->getMatrix() * world;
	}
	return world;
}

void OBDEntity::translate(glm::vec3 p) {
	TTransform* t = (TTransform*) translationNode -> getEntity();
	t -> translate(p);
	node_position += glm::vec3(p.x, p.y, p.z);
}

void OBDEntity::rotate(glm::vec3 r, f32 angle) {
	TTransform* t = (TTransform*) rotationNode -> getEntity();
	t -> rotate(r, angle);

	// The angles that setRotation would need to get this matrix, which is X * Y * Z
	glm::mat4 m = t -> getMatrix();
	f32 cosY = std::sqrt(m[0][0] * m[0][0] + m[1][0] * m[1][0]);
	node_rotation.y = std::atan2(m[2][0], cosY);
	if (cosY > 1e-5) {
		node_rotation.x = std::atan2(-m[2][1], m[2][2]);
		node_rotation.z = std::atan2(-m[1][0], m[0][0]);
	} else {
		// X and Z turn around the same axis
		node_rotation.x = std::atan2(m[1][2], m[1][1]);
		node_rotation.z = 0;
	}
	node_rotation = glm::degrees(node_rotation);
}

void OBDEntity::scale(glm::vec3 s) {
	TTransform* t = (TTransform*) scaleNode -> getEntity();
	t -> scale(s);
	node_scale *= s;
}

void OBDEntity::setPosition(glm::vec3 p) {
	TTransform* t = (TTransform*) translationNode -> getEntity();
	glm::vec3 o = p - node_position;
	t -> translate(o);
	node_position = p;
}

void OBDEntity::setRotation(glm::vec3 r) {
	TTransform* t = (TTransform*) rotationNode -> getEntity();
	t -> identity();
	if (r.x != 0) t -> rotate(glm::vec3(1, 0, 0), r.x);
	if (r.y != 0) t -> rotate(glm::vec3(0, 1, 0), r.y);
	if (r.z != 0) t -> rotate(glm::vec3(0, 0, 1), r.z);
	node_rotation = r;
}

void OBDEntity::setScale(glm::vec3 s) {
	TTransform* t = (TTransform*) scaleNode -> getEntity();
	t -> identity();
	t -> scale(s);
	node_scale = s;
}

void OBDEntity::setActive(bool a) {
	getFirstNode() -> setActive(a);
}

glm::vec3 OBDEntity::getPosition() {
	return node_position;
}

glm::vec3 OBDEntity::getRotation() {
	return node_rotation;
}

glm::vec3 OBDEntity::getScale() {
	return node_scale;
}

bool OBDEntity::getActive() {
	return getFirstNode() -> getActive();
}

TNode *OBDEntity::getFirstNode() {
	return translationNode;
}

TNode *OBDEntity::getLastNode() {
	return scaleNode;
}