#include "ResourceIMG.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image/stb_image.h>

ResourceIMG::ResourceIMG() {
	resource = nullptr;
	glTextureSet = false;
}

ResourceIMG::~ResourceIMG() {
	ResourceIMG::release();
}

void ResourceIMG::load(const char *path) {
    resource = stbi_load(
        path,
        &width, &height, &channels,
        STBI_default
    );
    if (!resource) {
        std::cerr << "Error: no se pudo leer la imagen '" << path << "'." << std::endl;
        exit(0);
    } 
}

void ResourceIMG::release() {
    stbi_image_free(resource);
	resource = nullptr;

	if (glTextureSet) glDeleteTextures(1, &textureID);
	glTextureSet = false;
}

void ResourceIMG::setGLTexture(){
	if (!glTextureSet){
		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);
		
		// Nice trilinear filtering ...
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

		// Rows are tightly packed, whatever their width
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		// Greyscale images only have red (and green, used as alpha): read them as grey instead of red
		if (channels == 1) {
			GLint swizzle[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
			glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
		} else if (channels == 2) {
			GLint swizzle[] = {GL_RED, GL_RED, GL_RED, GL_GREEN};
			glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
		}

		if (channels == 1)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, resource);
		else if (channels == 2)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RG, width, height, 0, GL_RG, GL_UNSIGNED_BYTE, resource);
		else if (channels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, resource);
		else if (channels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, resource);

		// ... which requires mipmaps. They are generated from the image, so it has to be uploaded first.
		glGenerateMipmap(GL_TEXTURE_2D);

		glBindTexture(GL_TEXTURE_2D, 0);

		glTextureSet = true;
	}
}

void ResourceIMG::setIdentifier(const char *i) {
    identifier = i;
}

const char *ResourceIMG::getIdentifier() {
    return identifier;
}

unsigned char *ResourceIMG::getResource() {
    return resource;
}

i32 ResourceIMG::getWidth() { 
    return width;
}

i32 ResourceIMG::getHeight() {
    return height;
}

i32 ResourceIMG::getChannels() {
    return channels;
}

GLuint ResourceIMG::getTextureID() {
    return textureID;
}