#include "ResourceGLSL.h"

ResourceGLSL::ResourceGLSL() {

}

ResourceGLSL::~ResourceGLSL() {
	
}

void ResourceGLSL::load(const char *path) {
    setIdentifier(path);
    std::string file_path(path);
    
    // The folders only count if the name of the file does not say it
    std::string name = file_path.substr(file_path.find_last_of('/') + 1);
    if (name.find("vertex") == std::string::npos && name.find("fragment") == std::string::npos) name = file_path;

    std::size_t vertexFound = name.find("vertex");
    std::size_t fragmentFound = name.find("fragment");

    if (vertexFound != std::string::npos) {
        type = OBDEnums::ShaderType::VERTEX;
    } else if (fragmentFound != std::string::npos) {
        type = OBDEnums::ShaderType::FRAGMENT;
    } else {
        throw OBDError("tipo de shader desconocido (" + file_path + "), utiliza la palabra vertex o fragment en el nombre para su reconocimiento");
    }

    std::ifstream shaderStream(file_path, std::ios::in);
    if (shaderStream.is_open()) {
        std::stringstream sstr;
        sstr << shaderStream.rdbuf();
        shaderCode = sstr.str();
        shaderStream.close();
    } else {
        throw OBDError("imposible abrir el shader " + file_path + ", revisa la ruta y los permisos");
    }
}

void ResourceGLSL::release() {
}

std::string *ResourceGLSL::getShaderCode() {
    return &shaderCode;
}

OBDEnums::ShaderType ResourceGLSL::getShaderType() {
    return type;
}