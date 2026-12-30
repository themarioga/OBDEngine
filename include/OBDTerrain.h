#ifndef OBDTERRAIN_H
#define OBDTERRAIN_H

#include <ter-terrain/ter-terrain.h>
#include <ter-terrain/octree.h>

#include "OBDSelectable.h"
#include "OBDSceneNode.h"
#include "OBDTexture.h"

#include "ResourceManager/ResourceIMG.h"
#include "ResourceManager/ResourceOBJ.h"
#include "ResourceManager/ResourceMTL.h"

#include "Graphics/TTransform.h"
#include "Graphics/TMesh.h"

// It is not found by the functions getCollisions until it has an identifier: see setID
class OBDTerrain : public OBDSelectable {
	public:
		/**
		 * @brief Construct a new OBDTerrain object
		 * 
		 * @param parent
		 * @param image with the heights, of 3 pixels or more in each side
		 * @param y_offset 
		 * @param y_scale 
		 * @param step pixels between two vertices, 1 or more. It changes the detail, not the size: one pixel is one
		 * unit. It must leave at least 3 vertices in each side
		 */
		OBDTerrain(OBDSceneNode*, std::string, f32 y_offset, f32 y_scale, i32 step);

		/**
		 * @brief Destroy the OBDTerrain object
		 * 
		 */
		virtual ~OBDTerrain();
		
        /**
         * @brief Set the glslTexture object
         * 
         */
        void setTexture(OBDTexture*);

		/**
		 * @brief Get the first point of the terrain, where it is now, that a line touches. Deprecated: (0, 0, 0) may
		 * also be a point of the terrain. Use the next one
		 * 
		 * @param line in coordinates of the world
		 * @return glm::vec3 in coordinates of the world. (0, 0, 0) if it does not touch it
		 */
		__attribute__((deprecated("use getRayCollision(OBDLine, glm::vec3 &)"))) glm::vec3 getRayCollision(OBDLine);

		/**
		 * @brief Get the first point of the terrain, where it is now, that a line touches between its two ends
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

		aabb::AABB getBoundingBox();

		bool isSelectable();

		/**
		 * @brief Unlike the objects, it is the surface that has to be touched, and not only the box, because everything
		 * over the terrain is inside it
		 * 
		 */
		bool isTouched(const OBDLine &line, f32 &distance);
	private:
		// The box that contains it in the world
		void getWorldBox(glm::vec3 &min, glm::vec3 &max);

		// The first point after the start of the line, even if it is after its end when it is endless
		bool findCollision(OBDLine, bool endless, glm::vec3 &point);

		TerTerrain *terrain;
		SDF *octree;
		std::vector<glm::vec3> vertex_vector;

		// Buffers
		GLuint vboid;
		GLuint iboid;
		
        glslMesh *mesh;
        OBDMaterial *material;

		TNode* terrainNode;
};

#endif