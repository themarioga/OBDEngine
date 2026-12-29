#ifndef OBDSCENENODE_H
#define OBDSCENENODE_H

#include <aabbtree/AABB.h>

#include "OBDEntity.h"

#include "Graphics/TTransform.h"

class OBDObject;

class OBDSceneNode : public OBDEntity {
    public:
        /**
         * @brief create a new scene node
         * 
         * @param parent 
         */
        OBDSceneNode(TNode*);

        /**
         * @brief create a new scene node as a child of a given scene node
         * 
         * @param parent 
         */
        OBDSceneNode(OBDSceneNode*);

        /**
         * @brief create a new scene node as a child of a node that is below a scene node, such as the one of a shader
         * 
         * @param parent 
         * @param owner scene node above it
         */
        OBDSceneNode(TNode*, OBDSceneNode*);

        /**
         * @brief Destroy the OBDSceneNode object
         * 
         */
        virtual ~OBDSceneNode();

        /**
         * @brief add a child to this scenenode children list
         * 
         */
        void addChild(OBDEntity *);

        /**
         * @brief add a child to this scenenode children list
         * 
         */
        void addChild(TNode *);

		/**
		 * @brief reset this node's model matrix
		 * 
		 */
		void refreshModelMatrix(glm::mat4);

		/**
		 * @brief add this scenenode bounding box to the octree
		 * 
         * @param id
         * @param bounding box
		 */
		void insertBoundingBox(u32, aabb::AABB);

		/**
		 * @brief refresh this scenenode's bounding box in the octree
		 * 
         * @param id
         * @param bounding box
		 */
		void refreshBoundingBox(u32, aabb::AABB);

		/**
		 * @briefremove this scenenode's bounding from the octree
		 * 
         * @param id
		 */
		void removeBoundingBox(u32);

		/**
		 * @brief Get the objects created in this node whose box is touched by a line, without any order
		 * 
		 * @param line in coordinates of the world
		 * @return their identifiers
		 */
		std::vector<u32> getCollisionID(OBDLine);

		/**
		 * @brief Get the objects created in this node, or in any node below it, whose box is touched by a line between
		 * its two ends. The hidden ones, and the ones with 0 as identifier, are ignored
		 * 
		 * @param line in coordinates of the world
		 * @return the objects, from the closest to the start of the line to the farthest
		 */
		std::vector<OBDObject*> getCollisions(OBDLine);

    private:
		friend class OBDEntity;

		// With the distance to each object, from 0 to 1
		void findCollisions(const OBDLine &, std::vector<std::pair<f32, OBDObject*>> &);

		void registerDependent(OBDEntity *);

		void unregisterDependent(OBDEntity *);

        std::vector<OBDEntity*> children;

		// Entities whose parent pointer is this node
		std::vector<OBDEntity*> dependents;

		aabb::Tree octree;
};

#endif