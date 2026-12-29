#include "OBDObject.h"

OBDObject::OBDObject(OBDSceneNode* p, u32 id, ResourceOBJ *obj, ResourceMTL *mtl) : OBDEntity(p) {
	resourceUse = obj->use();
	meshes = new std::map<std::string, OBDMesh*>();
	materials = new std::map<std::string, OBDMaterial*>();

    std::map<std::string, ResourceMesh*> *meshmap = obj->getMeshes();

    for (std::map<std::string, ResourceMesh*>::iterator it = meshmap->begin(); it != meshmap->end(); ++it) {
		obj->setupMesh(it->second);

		glslMesh *tmp = new glslMesh();
		tmp->VAO = it->second->VAO;
		tmp->num_indices = it->second->numIndices;
		tmp->hasBounds = true;
		tmp->aabbMin = it->second->aabbMin;
		tmp->aabbMax = it->second->aabbMax;

		OBDMaterial *tempMat = createMaterial(mtl, it->second->defaultMaterialName);

        OBDMesh *tempMesh = new OBDMesh(tmp, tempMat);
		tempMesh->setMaterialName(it->second->defaultMaterialName);
		tempMesh->setBoundingBox(it->second->aabbMin, it->second->aabbMax);

        tempMesh->getFirstNode()->setParent(scaleNode);
        scaleNode->addChild(tempMesh->getFirstNode());

        meshes->insert(std::pair<std::string, OBDMesh*>(it->second->name, tempMesh));
    }

	obj->freeGeometry();

	ID = id;

	parent = nullptr;
	if (ID) refreshBoundingBox();
	parent = p;

	if (ID) p -> insertBoundingBox(ID, boundingBox);
}

OBDObject::~OBDObject() {
    for (std::map<std::string, OBDMesh*>::iterator it = meshes->begin(); it != meshes->end(); ++it) {
        delete it->second;
    }
    meshes->clear();

	delete meshes;
	meshes = nullptr;

	// The map may also hold materials given through setMaterial, which belong to the caller
	delete materials;
	materials = nullptr;

	for (std::vector<OBDMaterial*>::iterator it = ownedMaterials.begin(); it != ownedMaterials.end(); ++it) {
		delete *it;
	}
	ownedMaterials.clear();
	
	if (parent != nullptr && ID) parent -> removeBoundingBox(ID);
}

OBDMaterial *OBDObject::createMaterial(ResourceMTL *mtl, std::string name) {
	std::map<std::string, OBDMaterial*>::iterator it = materials->find(name);
	if (it != materials->end()) return it->second;

	OBDMaterial *material = new OBDMaterial(mtl, name);
	ownedMaterials.push_back(material);
	materials->insert(std::pair<std::string, OBDMaterial*>(name, material));
	return material;
}

void OBDObject::refreshBoundingBox() {
	if (ID) {
		meshes->begin()->second->refreshBoundingBox();
		aabb::AABB matrix = meshes->begin()->second->getBoundingBox();
		for (std::map<std::string, OBDMesh*>::iterator i = meshes->begin(); i != meshes->end(); ++i) {
			i->second->refreshBoundingBox();
			matrix.merge(matrix, i->second->getBoundingBox());
		}
		bool moved = matrix.lowerBound != boundingBox.lowerBound || matrix.upperBound != boundingBox.upperBound;
		boundingBox = matrix;

		if (parent != nullptr && moved) {
			parent -> refreshBoundingBox(ID, boundingBox);
		}
	}
}

void OBDObject::refreshModelMatrix(glm::mat4 parent) {
	OBDEntity::refreshModelMatrix(parent);
    for (std::map<std::string, OBDMesh*>::iterator i = meshes->begin(); i != meshes->end(); ++i) {
		i->second->refreshModelMatrix(model_matrix);
	}
}

void OBDObject::setMaterial(std::string s, OBDMaterial *mtl) {
	std::map<std::string, OBDMesh*>::iterator it = meshes->find(s);
	if (it != meshes->end()) {
		it->second->setMaterial(mtl);
		materials->at(it->second->getMaterialName()) = mtl;
	}
}

void OBDObject::setMaterials(ResourceMTL *mtl) {
	std::vector<OBDMaterial*> previousMaterials;
	previousMaterials.swap(ownedMaterials);
	materials->clear();

	//Create new materials
    for (std::map<std::string, OBDMesh*>::iterator it = meshes->begin(); it != meshes->end(); ++it) {
        it->second->setMaterial(createMaterial(mtl, it->second->getMaterialName()));
    }

	//Delete previous materials, now that no mesh uses them
	for (std::vector<OBDMaterial*>::iterator it = previousMaterials.begin(); it != previousMaterials.end(); ++it) {
		delete *it;
	}

	// A copy, because loading them sets it again
	std::function<void(ResourceMTL*)> load = textureLoader;
	if (load) load(mtl);
}

OBDMesh *OBDObject::getMesh(std::string meshName) {
	std::map<std::string, OBDMesh*>::iterator i = meshes->find(meshName);
	if (i != meshes->end()) return i->second;
    else return nullptr;
}

std::map<std::string, OBDMesh*> *OBDObject::getMeshes() {
    return meshes;
}

u32 OBDObject::getMeshAmount() {
    return meshes->size();
}

OBDMaterial *OBDObject::getMaterial(std::string meshName) {
	std::map<std::string, OBDMaterial*>::iterator i = materials->find(meshName);
	if (i != materials->end()) return i->second;
    else return nullptr;
}

std::map<std::string, OBDMaterial*> *OBDObject::getMaterials() {
    return materials;
}

aabb::AABB OBDObject::getBoundingBox() {
	refreshBoundingBox();
	return boundingBox;
}

u32 OBDObject::getID() {
	return ID;
}