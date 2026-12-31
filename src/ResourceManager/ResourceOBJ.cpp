#include "ResourceOBJ.h"

#include <objloader/OBJ_Loader.h>
#include <glm/glm.hpp>
#include <set>

static void deleteMesh(ResourceMesh *mesh) {
	if (mesh->isSetup) {
		glDeleteBuffers(1, &mesh->VBO);
		glDeleteBuffers(1, &mesh->IBO);
		glDeleteVertexArrays(1, &mesh->VAO);
	}
	delete mesh->vbo;
	delete mesh->ibo;
	delete mesh;
}

ResourceOBJ::ResourceOBJ() {
	meshArray = new std::map<std::string, ResourceMesh*>();
	geometryGiven = false;
}

ResourceOBJ::~ResourceOBJ() {
	ResourceOBJ::release();
    delete meshArray;
	meshArray = nullptr;
}

void ResourceOBJ::load(const char *path) {
    setIdentifier(path);
    objl::Loader loader;
    
    bool loadout;
    try {
        loadout = loader.LoadFile(path);
    } catch (const objl::LoadError &e) {
        throw OBDError(e.what());
    }
    if (!loadout) {
        throw OBDError(std::string("no se pudo abrir el fichero ") + path);
    }

    if (loader.ignoredFaces > 0) {
        std::cerr << "Aviso: " << path << " tiene " << loader.ignoredFaces << " caras de menos de tres vertices, que no se dibujan" << std::endl;
    }

    defaultMaterialPath = loader.pathToMaterial;

    // The first mesh with each name keeps it. The rest take the first name_2, name_3... that is free
    std::set<std::string> names;
    std::vector<objl::Mesh*> repeated;
    for (size_t i = 0; i < loader.LoadedMeshes.size(); i++) {
        if (!names.insert(loader.LoadedMeshes[i].MeshName).second) repeated.push_back(&loader.LoadedMeshes[i]);
    }
    std::map<std::string, i32> numbers;
    for (size_t i = 0; i < repeated.size(); i++) {
        const std::string name = repeated[i]->MeshName;
        i32 &number = numbers.insert(std::make_pair(name, 2)).first->second;
        do {
            repeated[i]->MeshName = name + "_" + std::to_string(number++);
        } while (!names.insert(repeated[i]->MeshName).second);
    }

    for (i32 i = 0; i < loader.LoadedMeshes.size(); i++) {
        // Copy one of the loaded meshes to be our current mesh
        objl::Mesh curMesh = loader.LoadedMeshes[i];

        ResourceMesh *tempMesh = new ResourceMesh();

        std::vector<f32> *vbo = new std::vector<f32>();

        tempMesh->name = curMesh.MeshName;
        tempMesh->defaultMaterialName = curMesh.MeshMaterial.name;
		tempMesh->isSetup = false;

        vbo->reserve(curMesh.Vertices.size() * 8);

        // Min and max bounding box
        glm::vec3 min(curMesh.Vertices[0].Position.X,curMesh.Vertices[0].Position.Y,curMesh.Vertices[0].Position.Z);
        glm::vec3 max(curMesh.Vertices[0].Position.X,curMesh.Vertices[0].Position.Y,curMesh.Vertices[0].Position.Z);

        for (i32 j = 0; j < curMesh.Vertices.size(); j++) {
            vbo->push_back(curMesh.Vertices[j].Position.X);
            vbo->push_back(curMesh.Vertices[j].Position.Y);
            vbo->push_back(curMesh.Vertices[j].Position.Z);
            vbo->push_back(curMesh.Vertices[j].Normal.X);
            vbo->push_back(curMesh.Vertices[j].Normal.Y);
            vbo->push_back(curMesh.Vertices[j].Normal.Z);
            vbo->push_back(curMesh.Vertices[j].TextureCoordinate.X);
            vbo->push_back(1.0f - curMesh.Vertices[j].TextureCoordinate.Y);

            glm::vec3 act(curMesh.Vertices[j].Position.X,curMesh.Vertices[j].Position.Y,curMesh.Vertices[j].Position.Z);
            
            if (act.x <= min.x) {
				min.x = act.x;
			}

			if (act.y <= min.y) {
                min.y = act.y;
            }
			
			if (act.z <= min.z) {
				min.z = act.z;
			}

            if (act.x >= max.x) {
				max.x = act.x;
			}
			
			if (act.y >= max.y) {
				max.y = act.y;
			}

			if (act.z >= max.z) {
                max.z = act.z;
            }
        }

        tempMesh->aabbMin = min;
        tempMesh->aabbMax = max;
        
        tempMesh->vbo = vbo;
        tempMesh->ibo = new std::vector<u32>(curMesh.Indices.begin(), curMesh.Indices.end());
        tempMesh->numValues = tempMesh->vbo->size();
        tempMesh->numIndices = tempMesh->ibo->size();

        meshArray->insert(std::pair<std::string, ResourceMesh*>(curMesh.MeshName, tempMesh));
    }
    file = path;
}

static bool isFree(const ResourceMesh *mesh) {
	return mesh->vbo->size() != mesh->numValues || mesh->ibo->size() != mesh->numIndices;
}

void ResourceOBJ::freeGeometry() {
	// Without a file it could not be read again
	if (geometryGiven || file.empty()) return;
	for (std::map<std::string, ResourceMesh*>::iterator it = meshArray->begin(); it != meshArray->end(); ++it) {
		if (!it->second->isSetup) continue;
		std::vector<f32>().swap(*it->second->vbo);
		std::vector<u32>().swap(*it->second->ibo);
	}
}

void ResourceOBJ::readGeometry() {
	bool missing = false;
	for (std::map<std::string, ResourceMesh*>::iterator it = meshArray->begin(); it != meshArray->end(); ++it) {
		missing |= isFree(it->second);
	}
	if (!missing || file.empty()) return;

	ResourceOBJ again;
	again.load(file.c_str());
	// Everything or nothing
	for (std::map<std::string, ResourceMesh*>::iterator it = meshArray->begin(); it != meshArray->end(); ++it) {
		std::map<std::string, ResourceMesh*>::iterator other = again.meshArray->find(it->first);
		if (other == again.meshArray->end() || other->second->numValues != it->second->numValues || other->second->numIndices != it->second->numIndices) {
			throw OBDError("el modelo '" + file + "' ha cambiado desde que se cargó");
		}
	}
	for (std::map<std::string, ResourceMesh*>::iterator it = meshArray->begin(); it != meshArray->end(); ++it) {
		if (!isFree(it->second)) continue;
		ResourceMesh *other = again.meshArray->at(it->first);
		it->second->vbo->swap(*other->vbo);
		it->second->ibo->swap(*other->ibo);
	}
}

void ResourceOBJ::release() {
	for (std::map<std::string, ResourceMesh*>::iterator it = meshArray->begin(); it != meshArray->end(); ++it) {
		deleteMesh(it->second);
	}
    meshArray->clear();
	file.clear();
	geometryGiven = false;
}

void ResourceOBJ::setupMesh(ResourceMesh *mesh) {
	if (!mesh->isSetup){
		// create buffers/arrays
		glGenVertexArrays(1, &mesh->VAO);
		glGenBuffers(1, &mesh->VBO);
		glGenBuffers(1, &mesh->IBO);

		glBindVertexArray(mesh->VAO);

		// load data into vertex buffers
		glBindBuffer(GL_ARRAY_BUFFER, mesh->VBO);
		glBufferData(GL_ARRAY_BUFFER, mesh->vbo->size() * sizeof(f32), mesh -> vbo -> data(), GL_STATIC_DRAW);  

		// load data into index buffers
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh->IBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh -> ibo -> size() * sizeof(u32), mesh -> ibo -> data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (3 + 3 + 2) * sizeof(f32), BUFFER_OFFSET(0));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, (3 + 3 + 2) * sizeof(f32), BUFFER_OFFSET(3 * sizeof(f32)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, (3 + 3 + 2) * sizeof(f32), BUFFER_OFFSET((3 + 3) * sizeof(f32)));

		glBindVertexArray(0);

		mesh->isSetup = true;
	}
}

std::map<std::string, ResourceMesh*> *ResourceOBJ::getResource() {
	readGeometry();
	geometryGiven = true;
    return meshArray;
}

std::map<std::string, ResourceMesh*> *ResourceOBJ::getMeshes() {
    return meshArray;
}

std::string ResourceOBJ::getDefaultMaterialPath() {
    return defaultMaterialPath;
}