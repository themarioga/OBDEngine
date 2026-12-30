#include "OBDSceneNode.h"
#include "OBDObject.h"

OBDSceneNode::OBDSceneNode(TNode* parent) : OBDEntity() {
	parent -> addChild(translationNode);
}

OBDSceneNode::OBDSceneNode(OBDSceneNode* parent) : OBDEntity(parent) {
    parent -> addChild(this);
}

OBDSceneNode::~OBDSceneNode() {
}

void OBDSceneNode::addChild(OBDEntity *e) {
    e -> getFirstNode() -> setParent(scaleNode);
    scaleNode -> addChild(e -> getFirstNode());
}

void OBDSceneNode::addChild(TNode *e) {
    e -> setParent(scaleNode);
    scaleNode -> addChild(e);
}

void OBDSceneNode::refreshModelMatrix(glm::mat4 parent) {
	OBDEntity::refreshModelMatrix(parent);
    for (std::vector<OBDEntity*>::iterator i = children.begin(); i != children.end(); ++i) {
		OBDEntity *temp = *i;
		temp->refreshModelMatrix(model_matrix);
	}
}

// Whether the line touches the box, and how far from its start: from 0 to 1
static bool touches(const OBDLine &line, const aabb::AABB &box, f32 &distance) {
	f32 enter = 0, leave = 1;
	for (i32 i = 0; i < 3; i++) {
		const f32 start = line.start[i], direction = line.end[i] - start;
		if (direction == 0) {
			if (start < box.lowerBound[i] || start > box.upperBound[i]) return false;
			continue;
		}
		const f32 a = (box.lowerBound[i] - start) / direction, b = (box.upperBound[i] - start) / direction;
		enter = std::max(enter, std::min(a, b));
		leave = std::min(leave, std::max(a, b));
	}
	distance = enter;
	return enter <= leave;
}

// With the distance to each object, from 0 to 1
typedef std::vector<std::pair<f32, OBDObject*>> Collisions;

static void addCollision(TNode *node, const OBDLine &line, Collisions &found) {
	OBDObject *object = dynamic_cast<OBDObject*>(node->getOwner());
	f32 distance;
	if (object == nullptr || object->getID() == 0 || object->getMeshAmount() == 0) return;
	if (touches(line, object->getBoundingBox(), distance)) found.push_back(std::make_pair(distance, object));
}

// The same nodes that TNode::draw goes through
static void findCollisions(TNode *node, const OBDLine &line, Collisions &found) {
	if (!node->getActive()) return;
	if (node->getOwner() != nullptr) addCollision(node, line, found);
	const std::vector<TNode*> &children = node->getChildren();
	for (size_t i = 0; i < children.size(); i++) findCollisions(children[i], line, found);
}

static bool isHidden(TNode *node) {
	for (; node != nullptr; node = node->getParent()) {
		if (!node->getActive()) return true;
	}
	return false;
}

static std::vector<OBDObject*> sorted(Collisions &found) {
	std::stable_sort(found.begin(), found.end(), [](const std::pair<f32, OBDObject*> &a, const std::pair<f32, OBDObject*> &b) {
		return a.first < b.first;
	});

	std::vector<OBDObject*> objects;
	for (size_t i = 0; i < found.size(); i++) objects.push_back(found[i].second);
	return objects;
}

std::vector<u32> OBDSceneNode::getCollisionID(OBDLine line) {
	std::vector<u32> ids;
	if (isHidden(scaleNode)) return ids;

	Collisions found;
	const std::vector<TNode*> &below = scaleNode->getChildren();
	for (size_t i = 0; i < below.size(); i++) {
		if (below[i]->getActive()) addCollision(below[i], line, found);
	}
	const std::vector<OBDObject*> objects = sorted(found);
	for (size_t i = 0; i < objects.size(); i++) ids.push_back(objects[i]->getID());
	return ids;
}

std::vector<OBDObject*> OBDSceneNode::getCollisions(OBDLine line) {
	return getCollisions(getFirstNode(), line);
}

std::vector<OBDObject*> OBDSceneNode::getCollisions(TNode *node, OBDLine line) {
	Collisions found;
	if (!isHidden(node)) findCollisions(node, line, found);
	return sorted(found);
}
