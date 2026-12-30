#ifndef OBDMATERIAL_H
#define OBDMATERIAL_H

#include "OBDTypes.h"
#include "OBDEnums.h"

#include "OBDColor.h"
#include "OBDTexture.h"

#include "ResourceManager/ResourceMTL.h"

#include <memory>

class OBDMaterial {
	public:
		/**
		 * @brief Construct a new OBDMaterial object
		 * 
		 */
		OBDMaterial();
		/**
		 * @brief Construct a new OBDMaterial object
		 * 
		 */
		OBDMaterial(ResourceMTL*, std::string);
		/**
		 * @brief Destroy the OBDMaterial object
		 * 
		 */
		~OBDMaterial();

		/**
		 * @brief Set the Material Name 
		 * 
		 */
		void setMaterialName(std::string);
		/**
		 * @brief Set the Ambient Color: how much the surface reflects the ambient part of the lights. The rest does not
		 * depend on it
		 * 
		 */
		void setAmbientColor(OBDColor);
		/**
		 * @brief Set the Diffuse Color 
		 * 
		 */
		void setDiffuseColor(OBDColor);
		/**
		 * @brief Set the Specular Color 
		 * 
		 */
		void setSpecularColor(OBDColor);
		/**
		 * @brief Set the Specular Shininess 
		 * 
		 */
		void setSpecularShininess(i32);
		/**
		 * @brief Set the Texture 
		 * 
		 */
		void setTexture(OBDTexture *);
		/**
		 * @brief Set how much the object hides what is behind it. Unlike the alpha of the colors, that is not used, it
		 * works without any texture. If there is an alpha texture, both are multiplied
		 * 
		 * @param opacity from 0, invisible, to 1. Initially, the value d of its file, or 1
		 */
		void setOpacity(f32 opacity);

		f32 getOpacity();

		/**
		 * @brief Tell the engine that your own shader makes this material transparent, so it is drawn after the opaque
		 * ones and from back to front. With an opacity lower than 1 or an alpha texture it is not needed
		 * 
		 */
		void setTransparent(bool);

		/**
		 * @brief Whether it is transparent for any of these reasons
		 * 
		 */
		bool isTransparent();

		/**
		 * @brief Get the Material Name 
		 * 
		 * @return std::string 
		 */
		std::string getMaterialName();
		/**
		 * @brief Get the Ambient Color 
		 * 
		 * @return OBDColor 
		 */
		OBDColor getAmbientColor();
		/**
		 * @brief Get the Diffuse Color 
		 * 
		 * @return OBDColor 
		 */
		OBDColor getDiffuseColor();
		/**
		 * @brief Get the Specular Color 
		 * 
		 * @return OBDColor 
		 */
		OBDColor getSpecularColor();
		/**
		 * @brief Get the Specular Shininess 
		 * 
		 * @return i32 
		 */
		i32 getSpecularShininess();
		/**
		 * @brief Get the Texture 
		 * 
		 * @return OBDTexture* 
		 */
		OBDTexture *getTexture(OBDEnums::TextureTypes);
		/**
		 * @brief return the material data used in shader
		 * 
		 * @return glslMaterial* 
		 */
		glslMaterial *getGLSLMaterial();
		/**
		 * @brief 
		 * 
		 * @return glslTexture* 
		 */
		glslTexture *getGLSLActiveTextures();
		/**
		 * @brief Expires when the material is destroyed. For whoever keeps a pointer to it
		 * 
		 */
		std::weak_ptr<bool> getLife();
	private:
		std::shared_ptr<bool> life = std::make_shared<bool>(true);

		std::string name;

        glslMaterial *material;
		bool transparent = false;
		glslTexture *activeTextures;

		// Every texture that has been set, also the replaced ones, so they can be set again
		std::vector<OBDTexture*> ownedTextures;

		OBDTexture* diffuseTextureMap;
		OBDTexture* ambientOclusionsTextureMap;
		OBDTexture* specularTextureMap;
		OBDTexture* alphaTextureMap;
};

#endif