#ifndef OBDTERRAIN_H
#define OBDTERRAIN_H

#include <ter-terrain/ter-terrain.h>
#include <ter-terrain/octree.h>

#include "OBDEntity.h"
#include "OBDSceneNode.h"
#include "OBDTexture.h"

#include "ResourceManager/ResourceIMG.h"
#include "ResourceManager/ResourceOBJ.h"
#include "ResourceManager/ResourceMTL.h"

#include "Graphics/TTransform.h"
#include "Graphics/TMesh.h"

class OBDTerrain : public OBDEntity {
	public:
		/**
		 * @brief Construct a new OBDTerrain object
		 * 
		 * @param y_offset 
		 * @param y_scale 
		 * @param step 
		 */
		OBDTerrain(OBDSceneNode*, std::string, f32 y_offset, f32 y_scale, i32 step);

		/**
		 * @brief Destroy the OBDTerrain object
		 * 
		 */
		virtual ~OBDTerrain();
		
		/**
		 * @brief update the terrain's model matrix
		 * 
		 */
		void refreshModelMatrix(glm::mat4);

        /**
         * @brief Set the glslTexture object
         * 
         */
        void setTexture(OBDTexture*);

		/**
		 * @brief Get the first point of the terrain, where it is now, that a line touches
		 * 
		 * @param line in coordinates of the world
		 * @return glm::vec3 in coordinates of the world. (0, 0, 0) if it does not touch it
		 */
		glm::vec3 getRayCollision(OBDLine);

		/**
		 * @brief The same, but telling whether the line touches the terrain
		 * 
		 * @param line in coordinates of the world
		 * @param point where it touches it. It does not change if it does not
		 * @return whether it touches it
		 */
		bool getRayCollision(OBDLine, glm::vec3 &point);

		/**
		 * @brief get the height of the terrain, where it is now, in a point of the world
		 * 
		 * @param x 
		 * @param z 
		 * @return f32 y component. 0 if there is no terrain there
		 */
		f32 getY(f32 x, f32 z);

		/**
		 * @brief The same, but telling whether there is terrain in that point
		 * 
		 * @param x 
		 * @param z 
		 * @param y height. It does not change if there is no terrain
		 * @return whether there is terrain
		 */
		bool getY(f32 x, f32 z, f32 &y);

		/**
		 * @brief Get the Terrain Mesh object
		 * 
		 * @return TMesh* 
		 */
		TMesh *getTerrainMesh();
	private:
		TerTerrain *terrain;
		SDF *octree;
		std::vector<glm::vec3> vertex_vector;

		// Buffers
		std::vector<f32> *vbo;
		std::vector<u32> *ibo;
		GLuint vboid;
		GLuint iboid;
		
        glslMesh *mesh;
        OBDMaterial *material;

		TNode* terrainNode;
};

#endif