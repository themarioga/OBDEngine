// Play a video. It needs FFmpeg, and the engine compiled with USEVIDEO: make VIDEO=1
// Usage: 15_video [file] [frames per second]
#include "example.h"

int main(int argc, char **argv) {
	std::string path = argc > 1 ? argv[1] : "data/video.mp4";
	f32 framesPerSecond = argc > 2 ? atof(argv[2]) : 25;
	if (framesPerSecond <= 0) return 1;

	Example example("Video", "SPACE: pause");
	OBDEngine *engine = example.engine;
	engine->InitVideoSystem();

	// The same shader as the images. The video always fills the screen, in front of the scene, and has no sound
	OBDSceneNode *node = engine->createShaderedSceneNode("video", SHADERS "vertexShaderImageVideo.glsl", SHADERS "fragmentShaderImageVideo.glsl");
	OBDVideo *video = engine->createVideo(node, engine->getRegisteredShaderProgram("video"), path);
	video->setLoop(true);

	bool paused = false;
	f32 pending = 0;
	while (example.running()) {
		if (example.pressed(GLFW_KEY_SPACE)) paused = !paused;

		// While it plays, each call to draw() advances one frame. To keep the speed of the video, play it
		// only in the draws in which the next frame is due
		if (!paused) pending += example.delta;
		if (pending >= 1 / framesPerSecond) {
			pending = std::min(pending - 1 / framesPerSecond, 1 / framesPerSecond);
			video->play();
		} else {
			video->pause();
		}
		example.draw();
	}

	delete video;
	delete node;
}
