#ifndef OBDSELECTABLE_H
#define OBDSELECTABLE_H

#include <aabbtree/AABB.h>

#include "OBDEntity.h"

// What the functions getCollisions find: objects and animations. To know which one it is, use dynamic_cast
class OBDSelectable : public OBDEntity {
    public:
        /**
         * @brief Construct a new OBDSelectable object
         * 
         * @param parent 
         * @param id 0 if it cannot be selected
         */
        OBDSelectable(OBDSceneNode *parent, u32 id);

        virtual ~OBDSelectable();

        /**
         * @brief Get the identifier, that several objects and animations may share
         * 
         * @return u32 
         */
        u32 getID();

        /**
         * @brief Change the identifier
         * 
         * @param id 0 if it cannot be selected
         */
        void setID(u32 id);

        /**
         * @brief Get the box that contains what is seen where it is now, in coordinates of the world
         * 
         * @return aabb::AABB 
         */
        virtual aabb::AABB getBoundingBox() = 0;

        /**
         * @brief Whether it has an identifier and something to touch
         * 
         */
        virtual bool isSelectable();
    private:
        u32 ID;
};

#endif
