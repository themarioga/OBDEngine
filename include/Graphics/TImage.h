#ifndef TIMAGE_H
#define TIMAGE_H

#include "TEntity.h"
#include "../ResourceManager/ResourceIMG.h"

class TImage : public TEntity {
    public:
        /**
         * @brief Construct a new TImage object
         * 
         * @param programID shader to use to render this image.
         */
        TImage(GLuint programID, ResourceIMG *);

        /**
         * @brief Destroy the TImage object.
         * 
         */
        ~TImage();

        /**
         * @brief render the image on screen.
         * 
         */
        void beginDraw();

        /**
         * @brief free the buffer off the textures.
         * 
         */
        void endDraw();

		/**
		 * @brief Set the Position object
		 * 
		 * @param new position.
		 */
		void setPosition(glm::vec3 position);

		/**
		 * @brief Set its center in pixels from the top left corner of the window
		 */
		void setScreenPosition(glm::vec2 pixels, f32 z);

		/**
		 * @brief Get the Position object
		 * 
		 * @return glm::vec3 image position.
		 */
		glm::vec3 getPosition();
	private:
		void refreshMatrix();

		ResourceIMG *data;
		std::shared_ptr<void> resourceUse;

		GLuint programID;

		GLuint textureID;
		GLuint mvpID;

		GLuint VAO;
		GLuint vert_buf;
		GLuint elem_buf;

		glm::vec4 position;
		// Without a position it fills the screen
		bool placed;
		// The position comes from these pixels, and depends on the size of the window
		bool inPixels;
		glm::vec2 pixels;
		glm::vec2 screenSize;
		glm::mat4 vp;
		glm::mat4 m;
};

#endif