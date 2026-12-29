#include "OBDShaderProgram.h"

#include "Graphics/TEntity.h"

#include <memory>

OBDShaderProgram::OBDShaderProgram(ResourceGLSL* vs, ResourceGLSL* fs) {
	// If something fails, the destructor of this object is not called
	std::unique_ptr<TShader> vertex(new TShader(vs)), fragment(new TShader(fs));
	vertexShader = vertex.get();
	fragmentShader = fragment.get();

	pid = glCreateProgram();
	glAttachShader(pid, vertexShader->getShaderID());
	glAttachShader(pid, fragmentShader->getShaderID());
	
	glLinkProgram(pid);

	// Check the program
    GLint Result = GL_FALSE;
    i32 InfoLogLength;
	glGetProgramiv(pid, GL_LINK_STATUS, &Result);
	glGetProgramiv(pid, GL_INFO_LOG_LENGTH, &InfoLogLength);
	std::string log;
	if (InfoLogLength > 0) {
		std::vector<char> ProgramErrorMessage(InfoLogLength+1);
		glGetProgramInfoLog(pid, InfoLogLength, NULL, &ProgramErrorMessage[0]);
		log = &ProgramErrorMessage[0];
	}
	if (Result != GL_TRUE) {
		glDeleteProgram(pid);
		throw OBDError("no se pudo enlazar el programa de shaders\n" + log);
	}
	if (!log.empty()) std::cerr << "Aviso: " << log << std::endl;

	paramIDs = TEntity::cache.generateAllIDs(pid);
	vertex.release();
	fragment.release();
}

OBDShaderProgram::~OBDShaderProgram() {
	glDetachShader(pid, vertexShader->getShaderID());
	glDetachShader(pid, fragmentShader->getShaderID());
	glDeleteProgram(pid);
	TEntity::cache.releaseProgram(pid);
	// Each TShader deletes its own OpenGL shader
	delete vertexShader;
	delete fragmentShader;
	vertexShader = nullptr;
	fragmentShader = nullptr;
}
    
std::vector<GLuint> OBDShaderProgram::getParamIDs() {
	return paramIDs;
}
    
GLuint OBDShaderProgram::getShaderProgram() {
	return pid;
}