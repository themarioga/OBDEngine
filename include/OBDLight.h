#ifndef OBDLIGHT_H
#define OBDLIGHT_H

#include "OBDEntity.h"
#include "OBDSceneNode.h"
#include "OBDColor.h"

#include "Graphics/TTransform.h"
#include "Graphics/TLight.h"

class OBDLight {
    public:
        /**
         * @brief Construct a new OBDLight object. It only reaches what is drawn after it: to reach the whole scene,
         * use OBDEngine::createLight
         * 
         * @param parent the light follows its transformations, and it is off while the node is hidden
         * @param color 
         * @param intensity 
         * @param ambient 
         * @param attenuation 
         */
        OBDLight(OBDSceneNode* parent, OBDColor color, f32 intensity, f32 ambient, f32 attenuation);

        /**
         * @brief 
         * 
         */
        virtual ~OBDLight();

        /**
         * @brief Set the Color object
         * 
         * @param color
         * @param intensity 
         */
        void setColor(OBDColor color, f32 intensity);

		/**
		 * @brief Set the Ambient Coeficient object
		 * 
         * @param f32 
		 */
		void setAmbientCoeficient(f32);

		/**
		 * @brief Set the Attenuation Coeficient object
		 * 
         * @param f32 
		 */
		void setAttenuationCoeficient(f32);
        
        /**
         * @brief Set the position in its node
         * 
         * @param p 
         */
        void setPosition(glm::vec3 p);

        /**
         * @brief set the light to active or inactive
         * 
         * @param bool new light active state
         */
        void setActive(bool);

        /**
         * @brief Get the Position object
         * 
         * @return glm::vec3 
         */
        glm::vec3 getPosition();

        /**
         * @brief returns wether or not the light is active
         * 
         * @return true if the light is active
         * @return false otherwise
         */
        bool getActive();
        
        /**
         * @brief 
         * 
         * @return TLight* 
         */
        TLight* getLightEntity();

        /**
         * @brief Get the First Node object
         * 
         * @return TNode* 
         */
        TNode *getFirstNode();

        /**
         * @brief Set the Type object
         * 
         * @param newType 
         */
        void setType(i32 t);

        /**
         * @brief Set where a spot (LIGHT_SPOT) or a directional light (LIGHT_DIRECTIONAL) shines, in its node. A spot
         * initially shines downwards. A directional light uses its position as the direction until this is called
         * 
         * @param direction 
         */
        void setDirection(glm::vec3 direction);

        glm::vec3 getDirection();

        /**
         * @brief Set how wide the cone of a spot is, in degrees from its center. Initially, 30
         * 
         * @param angle where the light ends
         */
        void setAngle(f32 angle);

        /**
         * @brief The same, with a softer or harder edge
         * 
         * @param angle where the light ends
         * @param inner where it starts to fade
         */
        void setAngle(f32 angle, f32 inner);
    private:
        // The one that is drawn. It can be in another place, to reach the whole scene: see OBDEngine::registerLight
        TNode* lightNode;
        // In the node where the light is
        TNode* anchor;
};

#endif