#include "OBDSceneNode.h"
#include "OBDObject.h"

OBDSceneNode::OBDSceneNode(TNode* parent) : OBDEntity() {
	octree = aabb::Tree();

	parent -> addChild(translationNode);
}

OBDSceneNode::OBDSceneNode(OBDSceneNode* parent) : OBDEntity(parent) {
	octree = aabb::Tree();

    parent -> addChild(this);
}

OBDSceneNode::OBDSceneNode(TNode* parent, OBDSceneNode* owner) : OBDSceneNode(parent) {
	this->parent = owner;
	owner -> registerDependent(this);
}

OBDSceneNode::~OBDSceneNode() {
	// The entities created under this node may outlive it
	for (std::vector<OBDEntity*>::iterator i = dependents.begin(); i != dependents.end(); ++i) {
		(*i)->parent = nullptr;
	}
	dependents.clear();
}

void OBDSceneNode::registerDependent(OBDEntity *e) {
	dependents.push_back(e);
}

void OBDSceneNode::unregisterDependent(OBDEntity *e) {
	dependents.erase(std::remove(dependents.begin(), dependents.end(), e), dependents.end());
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

void OBDSceneNode::insertBoundingBox(u32 id, aabb::AABB box) {
	octree.insertParticle(id, box.lowerBound, box.upperBound);
}

void OBDSceneNode::refreshBoundingBox(u32 id, aabb::AABB box) {
	octree.updateParticle(id, box.lowerBound, box.upperBound);
}

void OBDSceneNode::removeBoundingBox(u32 id) {
	octree.removeParticle(id);
}

std::vector<u32> OBDSceneNode::getCollisionID(OBDLine ray) {
	// They, or any node above them, may have moved
	for (std::vector<OBDEntity*>::iterator i = dependents.begin(); i != dependents.end(); ++i) {
		(*i)->refreshBoundingBox();
	}

	aabb::Ray r;
	r.rayStart = ray.start;
	r.rayEnd = ray.end;

	r.rayDirection = glm::normalize(ray.end - ray.start);
	r.rayInverseDirection.x = 1.0f/r.rayDirection.x;
	r.rayInverseDirection.y = 1.0f/r.rayDirection.y;
	r.rayInverseDirection.z = 1.0f/r.rayDirection.z;
	r.raySign.x = (r.rayInverseDirection.x < 0); 
	r.raySign.y = (r.rayInverseDirection.y < 0); 
	r.raySign.z = (r.rayInverseDirection.z < 0); 

	return octree.query(r);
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

std::vector<OBDObject*> OBDSceneNode::getCollisions(OBDLine line) {
	std::vector<std::pair<f32, OBDObject*>> found;
	findCollisions(line, found);
	std::stable_sort(found.begin(), found.end(), [](const std::pair<f32, OBDObject*> &a, const std::pair<f32, OBDObject*> &b) {
		return a.first < b.first;
	});

	std::vector<OBDObject*> objects;
	for (size_t i = 0; i < found.size(); i++) objects.push_back(found[i].second);
	return objects;
}

void OBDSceneNode::findCollisions(const OBDLine &line, std::vector<std::pair<f32, OBDObject*>> &found) {
	for (std::vector<OBDEntity*>::iterator i = dependents.begin(); i != dependents.end(); ++i) {
		if (!(*i)->getActive()) continue;
		f32 distance;
		if (OBDSceneNode *node = dynamic_cast<OBDSceneNode*>(*i)) {
			node->findCollisions(line, found);
		} else if (OBDObject *object = dynamic_cast<OBDObject*>(*i)) {
			if (object->getID() && touches(line, object->getBoundingBox(), distance)) found.push_back(std::make_pair(distance, object));
		}
	}
}
