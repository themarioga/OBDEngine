#ifndef OBDIMAGE_H
#define OBDIMAGE_H

#include "OBDEntity.h"
#include "OBDSceneNode.h"
#include "OBDShaderProgram.h"

#include "Graphics/TImage.h"

class OBDImage {
    public:
        /**
         * @brief Construct a new OBDImage object
         * 
         * @param parent
         * @param sp
         * @param img
         */
        OBDImage(OBDSceneNode* parent, OBDShaderProgram *, ResourceIMG *);

        /**
         * @brief Destroy the OBDImage object
         * 
         */
        virtual ~OBDImage();

        /**
         * @brief Set where it is from the center of the screen, in halves of the image and with Y downwards. To use
         * pixels, see setScreenPosition. The images are on the screen: they ignore the transformations of their node
         * 
         * @param p its z goes from -1 (behind the scene) to 1 (in front of it)
         */
        void setPosition(glm::vec3 p);

        /**
         * @brief Set where the center of the image is, in pixels from the top left corner of the window, as in
         * OBDEngine::getScreenPositionFromWorld. It is kept when the size of the window changes
         * 
         * @param pixels
         * @param z from -1 (behind the scene) to 1 (in front of it)
         */
        void setScreenPosition(glm::vec2 pixels, f32 z = 0.9);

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

    private:
        TNode* imageNode;
};

#endif