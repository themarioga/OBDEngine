#include "TVideo.h"

#ifdef USEVIDEO

#include <chrono>

// Seconds that it can be late before giving up skipping frames
#define MAX_DELAY 0.5

TVideo::TVideo(GLuint pID, VideoData *d){	
	programID = pID;
	data = d;

	play = false;
	loop = false;
	waiting = false;
	synchronize = true;
	start = frameTime = 0;

	const AVStream *stream = data->pFormatCtx->streams[data->videoStream];
	timeBase = stream->time_base.den > 0 ? stream->time_base.num / (double) stream->time_base.den : 0;
	const AVRational rate = stream->avg_frame_rate;
	frameDuration = rate.num > 0 && rate.den > 0 ? rate.den / (double) rate.num : 1 / 25.0;

	float quad[20] = {
		-1.0f,  1.0f, 0.0f, 0.0f, 0.0f,
		-1.0f, -1.0f, 0.0f, 0.0f, 1.0f,
		 1.0f, -1.0f, 0.0f, 1.0f, 1.0f,
		 1.0f,  1.0f, 0.0f, 1.0f, 0.0f
	};
	
	unsigned short elem[6] = {
		0, 1, 2,
		0, 2, 3
	};

	glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &vert_buf);
    glGenBuffers(1, &elem_buf);

	glBindVertexArray(VAO);

	// load data into vertex buffers
    glBindBuffer(GL_ARRAY_BUFFER, vert_buf);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);

	// load data into index buffers
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elem_buf);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(elem), elem, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (3 + 2) * sizeof(f32), BUFFER_OFFSET(0));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, (3 + 2) * sizeof(f32), BUFFER_OFFSET(3 * sizeof(f32)));
	
	glBindVertexArray(0);
	
	glActiveTexture(GL_TEXTURE0);
	glGenTextures(1, &frame_tex);
	glBindTexture(GL_TEXTURE_2D, frame_tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, data->pCodecCtx->width, data->pCodecCtx->height, 
		0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

	mvpID = glGetUniformLocation(programID, "MVP");
	textureID = glGetUniformLocation(programID, "videoTexture");
	
	setFullScreen();
}

TVideo::~TVideo(){
	glDeleteBuffers(1, &vert_buf);
	glDeleteBuffers(1, &elem_buf);
	glDeleteVertexArrays(1, &VAO);
	glDeleteTextures(1, &frame_tex);
}

void TVideo::beginDraw(){
	cache.flushAll();
	if (play) advance();
	// The window may have changed since it was placed
	if (placed && screenSize != cache.getScreenSize()) refreshMatrix();
	TCache::OwnProgram own(cache, programID);
	
	glUniformMatrix4fv(mvpID, 1, GL_FALSE, glm::value_ptr(mvp));

	//Texture
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, frame_tex);
	glUniform1i(textureID, 0);

	// Draw the triangles!
	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
	glBindVertexArray(0);
}

void TVideo::endDraw(){
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

static double getSeconds() {
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void TVideo::advance() {
	const double now = getSeconds();
	while (waiting || readFrame()) {
		// When it starts, or if it is too late to catch up, go on from this frame
		double delay = now - start - frameTime;
		if (synchronize || delay > MAX_DELAY) {
			start = now - frameTime;
			delay = 0;
		}
		synchronize = false;

		if (delay < 0) return;
		waiting = false;
		// If the next one is also due, nobody would see this one
		if (delay < frameDuration) uploadFrame();
	}
}

bool TVideo::readFrame() {
	bool finished = false, restarted = false;
	while (true) {
		int error = avcodec_receive_frame(data->pCodecCtx, data->pFrame);
		if (error == 0) break;

		if (error == AVERROR_EOF) {
			if (!loop || restarted) {
				// If it goes on later, the time stopped at the end does not count
				synchronize = true;
				return false;
			}
			// The first frame is due when the last one ends
			const bool wasSynchronized = !synchronize;
			const double end = start + frameTime + frameDuration;
			if (!seekFrame(0)) return false;
			restarted = true;
			finished = false;
			if (wasSynchronized) {
				synchronize = false;
				restart = end;
			}
			continue;
		}

		// It needs more packets
		error = av_read_frame(data->pFormatCtx, data->packet);
		if (error == AVERROR_EOF) {
			if (finished) return false;
			// The decoder can still hold some frames
			finished = true;
			avcodec_send_packet(data->pCodecCtx, NULL);
			continue;
		} else if (error != 0) {
			std::cerr << "Error " << error << " al leer el frame" << std::endl;
			return false;
		}
		if (data->packet->stream_index == data->videoStream) avcodec_send_packet(data->pCodecCtx, data->packet);
		av_packet_unref(data->packet);
	}

	const int64_t time = data->pFrame->best_effort_timestamp;
	if (time != AV_NOPTS_VALUE && timeBase > 0) frameTime = time * timeBase;
	else frameTime = restarted ? 0 : frameTime + frameDuration;
	if (restarted && !synchronize) start = restart - frameTime;
	waiting = true;
	return true;
}

void TVideo::uploadFrame() {
	// Convert the image from its native format to RGB
	sws_scale(data->sws_ctx, (uint8_t const * const *)data->pFrame->data,
			data->pFrame->linesize, 0, data->pCodecCtx->height,
			data->pFrameRGB->data, data->pFrameRGB->linesize);

	glBindTexture(GL_TEXTURE_2D, frame_tex);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, data->pCodecCtx->width,
		data->pCodecCtx->height, GL_RGB, GL_UNSIGNED_BYTE,
		data->pFrameRGB->data[0]);
}

bool TVideo::seekFrame(int s_frame) {
   int flags = AVSEEK_FLAG_FRAME;
   // Once the video is over there is no current frame, so its time is unknown
   if (data->pFrame->pkt_dts == AV_NOPTS_VALUE || s_frame < data->pFrame->pkt_dts)
   {
       flags |= AVSEEK_FLAG_BACKWARD;
   }

   if(av_seek_frame(data->pFormatCtx,data->videoStream,s_frame,flags) != 0)
   {
       printf("\nFailed to seek for time %d",s_frame);
      return false;
   }
	if(avformat_seek_file	(data->pFormatCtx,
		data->packet->stream_index,
		0,
		0,
		0,
		flags 
	) != 0){
		printf("\nFailed to seek for time %d",s_frame);
      return false;
	}
	av_read_play(data->pFormatCtx);

   avcodec_flush_buffers(data->pCodecCtx);
   waiting = false;
   synchronize = true;
   return true;
}

void TVideo::setPlay(bool p){
	if (p && !play) synchronize = true;
	play = p;
}

void TVideo::setLoop(bool l){
	loop = l;
}

void TVideo::resume(){
	synchronize = true;
}

void TVideo::setFullScreen(){
	placed = false;
	mvp = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f);
}

void TVideo::setScreenPosition(glm::vec2 c, glm::vec2 s, f32 z){
	placed = true;
	center = c;
	size = s;
	depth = z;
	refreshMatrix();
}

void TVideo::refreshMatrix(){
	screenSize = cache.getScreenSize();
	// The vertices go from -1 to 1, with Y upwards
	const glm::vec3 position(2 * center.x / screenSize.x - 1, 1 - 2 * center.y / screenSize.y, depth);
	mvp = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f) * glm::translate(glm::mat4(1.0f), position)
		* glm::scale(glm::mat4(1.0f), glm::vec3(size / screenSize, 1));
}

#endif