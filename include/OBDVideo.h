#ifndef OBDVIDEO_H
#define OBDVIDEO_H

#ifdef USEVIDEO

#include "OBDShaderProgram.h"
#include "OBDSceneNode.h"

#include "Graphics/TNode.h"

class OBDVideo {
    public:
		/**
		 * @brief Construct a new OBDVideo object
		 * 
		 * @param parent parent node
		 * @param program shader to render the video
		 * @param path 
		 */
		OBDVideo(OBDSceneNode* parent, OBDShaderProgram *program, std::string path);

		/**
		 * @brief Destroy the OBDVideo object
		 * 
		 */
		~OBDVideo();

		/**
		 * @brief Play it from where it is, at its own speed whatever the frames per second of the application are
		 * 
		 */
		void play();

		/**
		 * @brief Pause the video
		 * 
		 */
		void pause();
		/**
		 * @brief Set wether or not the video should loop
		 * 
		 */
		void setLoop(bool);

		/**
		 * @brief Place it on the screen, instead of filling it. It is kept when the size of the window changes
		 * 
		 * @param center in pixels from the top left corner of the window, as in OBDImage::setScreenPosition
		 * @param size in pixels. See getSize
		 * @param z from -1 (behind the scene) to 1 (in front of it)
		 */
		void setScreenPosition(glm::vec2 center, glm::vec2 size, f32 z = 0.9);

		/**
		 * @brief Fill the screen again, as when it is created
		 * 
		 */
		void setFullScreen();

		/**
		 * @brief Get the size of the video in its file, in pixels: to keep its proportions
		 * 
		 */
		glm::vec2 getSize();

		/**
		 * @brief Show or hide it. While it is hidden it does not advance, and then it goes on from where it was
		 * 
		 */
		void setActive(bool);

		bool getActive();
	private:
		void open(std::string path);
		void release();

		VideoData *data;
		TNode *videoNode;
};

#endif
#endif