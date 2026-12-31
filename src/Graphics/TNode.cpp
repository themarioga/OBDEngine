#include "TNode.h"
#include "TTransform.h"

TNode::TNode() {
    entity = nullptr;
    parent = nullptr;
    owner = nullptr;
    active = true;
}

TNode::TNode(TEntity *t) {
    entity = t;
    parent = nullptr;
    owner = nullptr;
    active = true;
}

TNode::TNode(TEntity *t, TNode *p) {
    entity = t;
    parent = nullptr;
    owner = nullptr;
    active = true;
    p -> addChild(this);
}

TNode::~TNode() {
    if (entity != nullptr) delete entity;
    if (parent != nullptr) parent -> removeChild(this);
    // Children are owned by whoever created them: just detach them.
    for (i32 i = 0; i < children.size(); i++) {
        children[i] -> parent = nullptr;
    }
}

void TNode::addChild(TNode *c) {
    // A node hangs from a single parent
    if (c -> parent != nullptr) c -> parent -> removeChild(c);
    children.push_back(c);
    c -> parent = this;
}

void TNode::removeChild(TNode *c) {
    children.erase(std::remove(children.begin(), children.end(), c), children.end());
    if (c -> parent == this) c -> parent = nullptr;
}

void TNode::draw() {
    if (!active) return;
    if (entity != nullptr) entity->beginDraw();
    for (i32 i=0; i<children.size(); i++) {
        children[i] -> draw();
    }
    if (entity != nullptr) entity->endDraw();
}

void TNode::setEntity(TEntity *e) {
    if (e == nullptr || e == entity) return;
    delete entity;
    entity = e;
}

void TNode::removeEntity() {
    delete entity;
    entity = nullptr;
}

TEntity *TNode::getEntity() {
    return entity;
}

void TNode::setActive(bool a) {
    active = a;
}

bool TNode::getActive() {
    return active;
}

void TNode::setParent(TNode *p) {
    if (p != nullptr) p -> addChild(this);
    else if (parent != nullptr) parent -> removeChild(this);
}

TNode *TNode::getParent() {
    return parent;
}

glm::mat4 TNode::getWorldMatrix() {
	glm::mat4 world(1.0f);
	for (TNode *n = this; n != nullptr; n = n->parent) {
		TTransform *t = dynamic_cast<TTransform*>(n->entity);
		if (t != nullptr) world = t->getMatrix() * world;
	}
	return world;
}

bool TNode::isVisible() {
	for (TNode *n = this; n != nullptr; n = n->parent) {
		if (!n->active) return false;
	}
	return true;
}

const std::vector<TNode*> &TNode::getChildren() {
    return children;
}

void TNode::setOwner(OBDEntity *o) {
    owner = o;
}

OBDEntity *TNode::getOwner() {
    return owner;
}
