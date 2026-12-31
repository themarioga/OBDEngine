#ifdef USEVIDEO

#include "OBDVideo.h"
#include "Graphics/TVideo.h"

#include <libavutil/error.h>

OBDVideo::OBDVideo(OBDSceneNode* parent, OBDShaderProgram *program, std::string path){
	data = new VideoData();
	videoNode = nullptr;

	// Initalizing these to NULL prevents segfaults!
	data->pFormatCtx = NULL;
	data->pCodecCtx = NULL;
	data->pCodec = NULL;
	data->packet = NULL;
	data->pFrame = NULL;
	data->pFrameRGB = NULL;
	data->buffer = NULL;
	data->sws_ctx = NULL;

	try {
		open(path);
	} catch (...) {
		release();
		throw;
	}

	//Create the node
    videoNode = new TNode(new TVideo(program->getShaderProgram(), data));
    parent->addChild(videoNode);
}

void OBDVideo::open(std::string path) {
	int error = 0;

	// open video
	if((error = avformat_open_input(&data->pFormatCtx, path.c_str(), NULL, NULL)) != 0) {
		throw OBDError("failed to open file: " + path);
	}
	
	// find stream info
	if(avformat_find_stream_info(data->pFormatCtx, NULL) < 0) {
		throw OBDError("failed to get stream info");
	}
	
	// dump debug info
	av_dump_format(data->pFormatCtx, 0, path.c_str(), 0);
	
	// Find the first video stream
	data->videoStream=-1;
	for(int i=0; i<data->pFormatCtx->nb_streams; i++) {
		if(data->pFormatCtx->streams[i]->codecpar->codec_type==AVMEDIA_TYPE_VIDEO) {
			data->videoStream=i;
			break;
		}
	}
	if(data->videoStream==-1) {
		throw OBDError("Didn't find a video stream");
	}
	
	// Find the decoder for the video stream
	AVCodecParameters *codecpar = data->pFormatCtx->streams[data->videoStream]->codecpar;
	data->pCodec=avcodec_find_decoder(codecpar->codec_id);
	if(data->pCodec==NULL) {
		throw OBDError("Unsupported codec!");
	}
	// Create the decoder context from the stream parameters
	data->pCodecCtx = avcodec_alloc_context3(data->pCodec);
	if(data->pCodecCtx == NULL || avcodec_parameters_to_context(data->pCodecCtx, codecpar) < 0) {
		throw OBDError("Couldn't create codec context");
	}

	// Open codec
	if(avcodec_open2(data->pCodecCtx, data->pCodec, NULL) < 0){
		throw OBDError("Couldn't open codec context");
	}
	
	// Allocate the packet and the video frame
	data->packet = av_packet_alloc();
	data->pFrame = av_frame_alloc();
	if(data->packet == NULL || data->pFrame == NULL){
		throw OBDError("Couldn't allocate packet or frame");
	}
	
	// Allocate an AVFrame structure
	data->pFrameRGB = av_frame_alloc();
	if(data->pFrameRGB == NULL){
		throw OBDError("Couldn't allocate frame");
	}

	data->pFrameRGB->width = data->pCodecCtx->width;
	data->pFrameRGB->height = data->pCodecCtx->height;
	data->pFrameRGB->format = AV_PIX_FMT_RGB24;

	// Determine required buffer size and allocate buffer
	data->numBytes=av_image_get_buffer_size(AV_PIX_FMT_RGB24, data->pCodecCtx->width, data->pCodecCtx->height, 32);
	data->buffer=(uint8_t *)av_malloc(data->numBytes*sizeof(uint8_t));
	
	// Assign appropriate parts of buffer to image planes in pFrameRGB
	// Note that pFrameRGB is an AVFrame, but AVFrame is a superset
	// of AVPicture
	av_image_fill_arrays(data->pFrameRGB->data, data->pFrameRGB->linesize, data->buffer, (AVPixelFormat)data->pFrameRGB->format, data->pFrameRGB->width, data->pFrameRGB->height, 1);
	
	// initialize SWS context for software scaling
	data->sws_ctx = sws_getContext(
		data->pCodecCtx->width,
		data->pCodecCtx->height,
		data->pCodecCtx->pix_fmt,
		data->pCodecCtx->width,
		data->pCodecCtx->height,
		AV_PIX_FMT_RGB24,
		SWS_BILINEAR,
		NULL,
		NULL,
		NULL
	);
}

OBDVideo::~OBDVideo(){
	release();
}

void OBDVideo::release() {
	// Free the RGB image
	if (data->buffer) av_free(data->buffer);
	if (data->pFrameRGB) av_frame_free(&data->pFrameRGB);
	
	// Free the YUV frame
	if (data->pFrame) av_frame_free(&data->pFrame);
	
	if (data->packet) av_packet_free(&data->packet);

	// Close the codec
	if (data->pCodecCtx) avcodec_free_context(&data->pCodecCtx);

	// Close the video file
	if (data->pFormatCtx) avformat_close_input(&data->pFormatCtx);

	if (data->sws_ctx) sws_freeContext(data->sws_ctx);

	delete videoNode;
	videoNode = nullptr;

	delete data;
	data = nullptr;
}

void OBDVideo::play(){
    TVideo* v = (TVideo*) videoNode -> getEntity();
	v -> setPlay(true);
}

void OBDVideo::pause(){
    TVideo* v = (TVideo*) videoNode -> getEntity();
	v -> setPlay(false);
}

void OBDVideo::setLoop(bool l){
    TVideo* v = (TVideo*) videoNode -> getEntity();
	v -> setLoop(l);
}

void OBDVideo::setScreenPosition(glm::vec2 center, glm::vec2 size, f32 z){
	((TVideo*) videoNode -> getEntity()) -> setScreenPosition(center, size, z);
}

void OBDVideo::setFullScreen(){
	((TVideo*) videoNode -> getEntity()) -> setFullScreen();
}

glm::vec2 OBDVideo::getSize(){
	return glm::vec2(data->pCodecCtx->width, data->pCodecCtx->height);
}

void OBDVideo::setActive(bool active){
	if (active && !getActive()) ((TVideo*) videoNode -> getEntity()) -> resume();
	videoNode -> setActive(active);
}

bool OBDVideo::getActive(){
	return videoNode -> getActive();
}
#endif