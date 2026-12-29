#include "OBDMesh.h"

OBDMesh::OBDMesh(glslMesh *m, OBDMaterial *mat) : OBDEntity() {
	aabbMin = glm::vec4(0,0,0,1);
	aabbMax = glm::vec4(1,1,1,1);

	mesh = m;

    meshNode = new TNode(new TMesh(m, mat), scaleNode);
}

OBDMesh::~OBDMesh() {
	delete meshNode;
	meshNode = nullptr;
	delete mesh;
	mesh = nullptr;
}

void OBDMesh::refreshBoundingBox() {
	// The box that contains the eight corners, wherever they are after rotating
	const glm::mat4 world = getWorldMatrix();
	glm::vec3 min, max;
	for (i32 i = 0; i < 8; i++) {
		glm::vec4 corner(i & 1 ? aabbMax.x : aabbMin.x, i & 2 ? aabbMax.y : aabbMin.y, i & 4 ? aabbMax.z : aabbMin.z, 1);
		glm::vec3 p(world * corner);
		min = i == 0 ? p : glm::min(min, p);
		max = i == 0 ? p : glm::max(max, p);
	}

	boundingBox = aabb::AABB(min, max);
}

void OBDMesh::setBoundingBox(glm::vec3 min, glm::vec3 max) {
	aabbMin = glm::vec4(min, 1);
	aabbMax = glm::vec4(max, 1);
}

void OBDMesh::setMaterial(OBDMaterial *mat) {
    TMesh* m = (TMesh*) meshNode -> getEntity();
    m->setMaterial(mat);
}

void OBDMesh::setMaterialName(std::string n) {
	materialName = n;
}

OBDMaterial *OBDMesh::getMaterial() {
    TMesh* m = (TMesh*) meshNode -> getEntity();
	return m->getMaterial();
}

std::string OBDMesh::getMaterialName() {
	return materialName;
}

TMesh* OBDMesh::getMeshEntity() {
    return (TMesh*) meshNode -> getEntity();
}

aabb::AABB OBDMesh::getBoundingBox() {
	return boundingBox;
}