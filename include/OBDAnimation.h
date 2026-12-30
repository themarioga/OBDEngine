#ifndef OBDANIMATION_H
#define OBDANIMATION_H

#include "OBDSelectable.h"
#include "OBDMesh.h"
#include "OBDMaterial.h"
#include "OBDSceneNode.h"

#include "Graphics/TTransform.h"

#include "ResourceManager/ResourceOBJ.h"

class OBDAnimation : public OBDSelectable {
    public:
        /**
         * @brief Construct a new OBDAnimation object. It cannot be selected until it has an identifier. See setID
         * 
         * @param parent parent node
         * @param objects vector containing all meshes that compose this animation. The animation takes ownership of the vector.
         * @param material material for all these meshes.
         */
        OBDAnimation(OBDSceneNode* parent, std::vector<ResourceOBJ*> *objects, ResourceMTL *material);

        /**
         * @brief Destroy the OBDAnimation object
         * 
         */
        ~OBDAnimation();

		/**
		 * @brief Go to the next frame, and to the first one after the last, whatever the time is. See update
		 * 
		 */
		void updateFrame();

		/**
		 * @brief Advance the frames of the given time. Call it in each frame of the application, so the speed of the
		 * animation does not depend on it. Without calling it, or if it is not active, the animation is stopped
		 * 
		 * @param milliseconds since the last call
		 */
		void update(f32 milliseconds);

		/**
		 * @brief Set the speed of update. Initially, 24
		 * 
		 * @param framesPerSecond
		 */
		void setFramesPerSecond(f32 framesPerSecond);

		f32 getFramesPerSecond();

		/**
		 * @brief Set wether or not this entity is active.
		 * 
		 */
		void setActive(bool) override;

		/**
		 * @brief Set the current frame index. To be used when jumping to a specific frame.
		 * 
		 * @param nFrame frame index.
		 */
		void setCurrentFrame(i32 nFrame);

		/**
		 * @brief Get the index of the frame that is seen
		 * 
		 */
		i32 getCurrentFrame();

		/**
		 * @brief Get the Number Of Frames object
		 * 
		 * @return i32 total amount of frames
		 */
		i32 getNumberOfFrames();

		/**
		 * @brief Get the Material object
		 * 
		 * @return OBDMaterial* current material.
		 */
		OBDMaterial *getMaterial();

		/**
		 * @brief Get the box that contains the frame that is seen, where it is now, in coordinates of the world. It
		 * changes with the frames
		 * 
		 * @return aabb::AABB 
		 */
		aabb::AABB getBoundingBox() override;

		/**
		 * @brief Whether it has an identifier and any frame
		 * 
		 */
		bool isSelectable() override;
    private:
		std::vector<ResourceOBJ*> *objects;
		std::vector<std::shared_ptr<void>> resourceUses;
		// Material
		OBDMaterial *material;
		// All frames
		std::vector<OBDMesh*> *frames;
		// Frame management
		i32 numberOfFrames;
		i32 currentFrame;
		i32 nextFrame;
		f32 framesPerSecond;
		// Part of the next frame that has already passed
		f32 pending;
};

#endif