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
	private:
		void open(std::string path);
		void release();

		VideoData *data;
		TNode *videoNode;
};

#endif
#endif