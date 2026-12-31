#include "ResourceMTL.h"

#define NAMESPACE mtl_objl
#include <objloader/OBJ_Loader.h>

static std::string inFolder(const std::string &folder, const std::string &name) {
	return mtl_objl::algorithm::isAbsolute(name) ? name : folder + name;
}

ResourceMTL::ResourceMTL() {
	materialArray = new std::map<std::string, ResourceMaterial*>();
}

ResourceMTL::~ResourceMTL() {
	ResourceMTL::release();
    delete materialArray;
	materialArray = nullptr;
}

void ResourceMTL::load(const char *path) {
    setIdentifier(path);
    mtl_objl::Loader loader;

    bool loadout = loader.LoadMaterials(path);
    if (!loadout) {
        throw OBDError(std::string("no se pudo abrir el fichero ") + path);
    }

    for (const std::string &w : loader.warnings) std::cerr << "Aviso: " << w << std::endl;

	std::string p(path);

	size_t last = p.rfind("/");
	std::string ret = p.substr(0,last+1);

    for (i32 i = 0; i < loader.LoadedMaterials.size(); i++) {
        // Copy one of the loaded meshes to be our current mesh
        mtl_objl::Material curMat = loader.LoadedMaterials[i];

        ResourceMaterial *tempMat = new ResourceMaterial();
        // Set the material properties
        tempMat -> materialName = curMat.name;
        tempMat -> ambientColor = glm::vec3(curMat.Ka.X, curMat.Ka.Y, curMat.Ka.Z);
        tempMat -> diffuseColor = glm::vec3(curMat.Kd.X, curMat.Kd.Y, curMat.Kd.Z);
        tempMat -> specularColor = glm::vec3(curMat.Ks.X, curMat.Ks.Y, curMat.Ks.Z);
        tempMat -> specularExponent = curMat.Ns;
        tempMat -> opticalDensity = curMat.Ni;
        tempMat -> dissolve = curMat.d;
        tempMat -> illumination = curMat.illum;
        if (curMat.map_Kd != "") tempMat -> diffuseTextureMap = inFolder(ret, curMat.map_Kd);
        if (curMat.map_Ka != "") tempMat -> ambientOclusionsTextureMap = inFolder(ret, curMat.map_Ka);
        if (curMat.map_Ks != "") tempMat -> specularTextureMap = inFolder(ret, curMat.map_Ks);
        if (curMat.map_d != "") tempMat -> alphaTextureMap = inFolder(ret, curMat.map_d);
        
        // Only the first material with a given name is kept
        if (!materialArray->insert(std::pair<std::string, ResourceMaterial*>(curMat.name, tempMat)).second) {
            std::cerr << "Aviso: el material '" << curMat.name << "' esta repetido en " << path << ": solo se usa el primero" << std::endl;
            delete tempMat;
        }
    }
}

void ResourceMTL::release() {
	for (std::map<std::string, ResourceMaterial*>::iterator it = materialArray->begin(); it != materialArray->end(); ++it) {
		delete it->second;
	}
    materialArray->clear();
}

std::map<std::string, ResourceMaterial*> *ResourceMTL::getResource() {
    return materialArray;
}