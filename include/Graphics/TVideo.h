#ifndef TVIDEO_H
#define TVIDEO_H

#ifdef USEVIDEO

#include "TEntity.h"

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

class TVideo : public TEntity {
    public:
        /**
         * @brief 
         * 
         */
        TVideo(GLuint programID, VideoData *);

        /**
         * @brief 
         * 
         */
        ~TVideo();

        /**
         * @brief 
         * 
         */
        void beginDraw();

        /**
         * @brief 
         * 
         */
        void endDraw();

		/**
		 * @brief 
		 * @param play
		 */
		void setPlay(bool);

		/**
		 * @brief Set the Loop
		 * @param loop
		 */
		void setLoop(bool);

		/**
		 * @brief See OBDVideo
		 */
		void setScreenPosition(glm::vec2 center, glm::vec2 size, f32 z);

		void setFullScreen();

		/**
		 * @brief Go on from the current frame, without skipping the ones of the time that has passed
		 */
		void resume();

		bool seekFrame(int s_frame);
	private:
		void refreshMatrix();

		// Shows the frame that belongs to the current time
		void advance();
		// Decodes the next frame, which waits in pFrame until its time. False if there are no more
		bool readFrame();
		// Uploads the decoded frame to the texture
		void uploadFrame();

		bool play;
		bool loop;

		// Whether there is a decoded frame that has not been shown
		bool waiting;
		// The next frame is due now, whatever its time
		bool synchronize;
		// In seconds: when the video started, or would have, and the time of the last frame inside it
		double start, frameTime;
		// When the video starts again
		double restart;
		double timeBase, frameDuration;

		VideoData *data;

		GLuint programID;

		GLuint mvpID;
		GLuint textureID;

		GLuint VAO;
		GLuint vert_buf;
		GLuint elem_buf;

		GLuint frame_tex;
		
		glm::mat4 mvp;

		// Without a position it fills the screen
		bool placed;
		// In pixels
		glm::vec2 center, size;
		f32 depth;
		// The one of the matrix
		glm::vec2 screenSize;
};

#endif
#endif