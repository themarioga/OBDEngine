#ifndef OBDOBJECT_H
#define OBDOBJECT_H

#include "OBDSelectable.h"
#include "OBDMesh.h"
#include "OBDSceneNode.h"
#include "OBDMaterial.h"

#include "ResourceManager/ResourceOBJ.h"
#include "ResourceManager/ResourceMTL.h"

class OBDObject : public OBDSelectable {
    public:
        /**
         * @brief Construct a new OBDMesh object
         * 
         * @param parent 
         * @param obj 
         * @param mtl nullptr if there is none: its materials are white
         */
        OBDObject(OBDSceneNode* parent, u32, ResourceOBJ *obj, ResourceMTL *mtl);

        /**
         * @brief Destroy the OBDObject object
         * 
         */
        virtual ~OBDObject();

        /**
         * @brief Set the Material object
         * 
         * @param mtl 
         */
        void setMaterial(std::string, OBDMaterial *mtl);

        /**
         * @brief Replace all the materials with the ones of a file that have the same name. If the textures of the
         * object were loaded, with createObject or OBDEngine::loadObjectTexturesFromMTL, the new ones are loaded in the
         * same way. If they were not, the new ones have no textures until loadObjectTexturesFromMTL is called
         * 
         * @param mtl 
         */
        void setMaterials(ResourceMTL *mtl);

        /**
         * @brief Get the Mesh object
         * 
         * @return TMesh* 
         */
        OBDMesh *getMesh(std::string);

        /**
         * @brief Get the Meshes object
         * 
         * @return std::map<std::string, OBDMesh*> 
         */
        std::map<std::string, OBDMesh*> *getMeshes();

        /**
         * @brief Get the OBDMaterial object
         * 
         * @return OBDMaterial* 
         */
        OBDMaterial *getMaterial(std::string);

        /**
         * @brief Get the OBDMaterial object
         * 
         * @return std::map<std::string, OBDMaterial*> 
         */
        std::map<std::string, OBDMaterial*> *getMaterials();

		/**
		 * @brief Get the box that contains the object where it is now, in coordinates of the world. Without meshes,
		 * it is only its position
		 * 
		 * @return aabb::AABB 
		 */
		aabb::AABB getBoundingBox() override;

		/**
		 * @brief Whether it has an identifier and any mesh
		 * 
		 */
		bool isSelectable() override;

        /**
         * @brief Get the Mesh Amount object
         * 
         * @return u32 
         */
        u32 getMeshAmount();
    private:
		friend class OBDEngine;

		// The meshes have the buffers of the model
		std::shared_ptr<void> resourceUse;

		// How the engine loaded the textures. Empty if it did not
		std::function<void(ResourceMTL*)> textureLoader;

        std::map<std::string, OBDMesh*> *meshes;
        std::map<std::string, OBDMaterial*> *materials;

		// The meshes with the same material name share it
		OBDMaterial *createMaterial(ResourceMTL *, std::string);

		// Materials created by this object
		std::vector<OBDMaterial*> ownedMaterials;
};

#endif