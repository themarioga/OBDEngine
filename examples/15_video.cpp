// Play a video. It needs FFmpeg, and the engine compiled with USEVIDEO: make VIDEO=1
// Usage: 15_video [file]
#include "example.h"

int main(int argc, char **argv) {
	std::string path = argc > 1 ? argv[1] : "data/video.mp4";

	Example example("Video", "SPACE: pause");
	OBDEngine *engine = example.engine;
	engine->InitVideoSystem();

	// The same shader as the images. The video always fills the screen, in front of the scene, and has no sound
	OBDSceneNode *node = engine->createShaderedSceneNode("video", SHADERS "vertexShaderImageVideo.glsl", SHADERS "fragmentShaderImageVideo.glsl");
	OBDVideo *video = engine->createVideo(node, engine->getRegisteredShaderProgram("video"), path);
	video->setLoop(true);

	// At its own speed, whatever the frames per second of the application are. It starts paused
	video->play();

	bool paused = false;
	while (example.running()) {
		if (example.pressed(GLFW_KEY_SPACE)) {
			paused = !paused;
			if (paused) video->pause();
			else video->play();
		}
		example.draw();
	}

	delete video;
	delete node;
}
