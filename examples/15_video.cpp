// Play a video. It needs FFmpeg, and the engine compiled with USEVIDEO: make VIDEO=1
// Usage: 15_video [file]
#include "example.h"

int main(int argc, char **argv) {
	std::string path = argc > 1 ? argv[1] : "data/video.mp4";

	Example example("Video", "SPACE: pause\nC: in a corner or in the whole screen\nH: hide or show");
	OBDEngine *engine = example.engine;
	engine->InitVideoSystem();

	// The same shader as the images. The video fills the screen until it is placed, and has no sound
	OBDSceneNode *node = engine->createShaderedSceneNode("video", SHADERS "vertexShaderImageVideo.glsl", SHADERS "fragmentShaderImageVideo.glsl");
	OBDVideo *video = engine->createVideo(node, engine->getRegisteredShaderProgram("video"), path);
	video->setLoop(true);

	// At its own speed, whatever the frames per second of the application are. It starts paused
	video->play();

	bool paused = false, corner = false;
	while (example.running()) {
		if (example.pressed(GLFW_KEY_SPACE)) {
			paused = !paused;
			if (paused) video->pause();
			else video->play();
		}
		if (example.pressed(GLFW_KEY_C)) {
			corner = !corner;
			// In pixels from the top left corner: 240 wide, with its own proportions
			glm::vec2 size = video->getSize() * (240 / video->getSize().x);
			if (corner) video->setScreenPosition(size / 2.0f + 20.0f, size);
			else video->setFullScreen();
		}
		// Hidden, it does not advance
		if (example.pressed(GLFW_KEY_H)) video->setActive(!video->getActive());
		example.draw();
	}

	delete video;
	delete node;
}
