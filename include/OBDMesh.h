#ifndef OBDMESH_H
#define OBDMESH_H

#include <aabbtree/AABB.h>

#include "OBDEntity.h"
#include "OBDMaterial.h"
#include "OBDTexture.h"

#include "Graphics/TMesh.h"

class OBDMesh : public OBDEntity {
    public:
        /**
         * @brief Construct a new OBDMesh object
         * 
         * @param mesh
         * @param material
         */
        OBDMesh(glslMesh*, OBDMaterial*);

        /**
         * @brief Destroy the OBDMesh object
         * 
         */
        ~OBDMesh();

		/**
		 * @brief sets the bounding box, before any transformation
         * 
         * @param min point
         * @param max point
		 * 
		 */
		void setBoundingBox(glm::vec3, glm::vec3);

        /**
         * @brief Set the OBDMaterial object
         * 
         * @param new material
         */
        void setMaterial(OBDMaterial*);

        /**
         * @brief Set the material name
         * 
         */
        void setMaterialName(std::string);

        /**
         * @brief returns the material
         * 
         * @return std::string 
         */
        OBDMaterial *getMaterial();

        /**
         * @brief returns the name of the material
         * 
         * @return std::string 
         */
        std::string getMaterialName();

        /**
         * @brief 
         * 
         * @return TMesh* 
         */
        TMesh* getMeshEntity();

		/**
		 * @brief Get the box that contains the mesh where it is now, in coordinates of the world
		 * 
		 * @return aabb::AABB 
		 */
		aabb::AABB getBoundingBox();
    private:
        TNode* meshNode;

		std::string materialName;

		glm::vec4 aabbMin;
		glm::vec4 aabbMax;
		
        glslMesh *mesh;
};

#endif