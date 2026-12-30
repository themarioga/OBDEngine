#include "ResourceJSON.h"

ResourceJSON::ResourceJSON() {

}

ResourceJSON::~ResourceJSON() {
    
} 

void ResourceJSON::load(const char *path) {
    setIdentifier(path);
    std::ifstream i(path);
    if (!i.is_open()) throw OBDError(std::string("no se pudo abrir el fichero ") + path);
    i >> j;
}

void ResourceJSON::release() {
    //Release json?
}

json *ResourceJSON::getJSON() {
    return &j;
}