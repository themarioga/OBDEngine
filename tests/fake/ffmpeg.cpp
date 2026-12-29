// Fake FFmpeg: a video of 4x4 pixels that lasts ffmpeg_frames frames, 100 per second,
// from the second 5. Its path cannot be "missing". Every allocation is a real one, so that
// AddressSanitizer notices the leaks.
#include "OBDTypes.h"
bool ffmpeg_no_decoder;
// Length, last frame converted, and frames decoded since the start
int ffmpeg_frames = 1000000, ffmpeg_shown = -1, ffmpeg_conversions = 0;
static int next_frame = 0, packets = 0;
static bool draining = false;
extern "C" {
int avformat_network_init(void){return 0;}
int avformat_open_input(AVFormatContext**c,const char*path,const AVInputFormat*,AVDictionary**){ if(std::string(path)=="missing") return -1; *c=(AVFormatContext*)calloc(1,sizeof(AVFormatContext)); (*c)->nb_streams=1; (*c)->streams=(AVStream**)calloc(1,sizeof(void*)); (*c)->streams[0]=(AVStream*)calloc(1,sizeof(AVStream)); (*c)->streams[0]->time_base={1,1000}; (*c)->streams[0]->avg_frame_rate={100,1}; next_frame=packets=0; draining=false; (*c)->streams[0]->codecpar=(AVCodecParameters*)calloc(1,sizeof(AVCodecParameters)); return 0; }
void avformat_close_input(AVFormatContext**c){ free((*c)->streams[0]->codecpar); free((*c)->streams[0]); free((*c)->streams); free(*c); *c=0; }
int avformat_find_stream_info(AVFormatContext*,AVDictionary**){return 0;} void av_dump_format(AVFormatContext*,int,const char*,int){}
static AVCodec cod; const AVCodec*avcodec_find_decoder(AVCodecID){return ffmpeg_no_decoder?0:&cod;}
AVCodecContext*avcodec_alloc_context3(const AVCodec*){ auto c=(AVCodecContext*)calloc(1,sizeof(AVCodecContext)); c->width=c->height=4; return c; }
int avcodec_open2(AVCodecContext*c,const AVCodec*,AVDictionary**){ c->priv_data=malloc(64); return 0; }
int avcodec_close(AVCodecContext*c){ free(c->priv_data); c->priv_data=0; return 0; } void avcodec_free_context(AVCodecContext**c){ avcodec_close(*c); free(*c); *c=0; }
AVPacket*av_packet_alloc(){return (AVPacket*)calloc(1,sizeof(AVPacket));} void av_packet_free(AVPacket**p){free(*p);*p=0;} int avcodec_parameters_to_context(AVCodecContext*,const AVCodecParameters*){return 0;}
AVFrame*av_frame_alloc(){return (AVFrame*)calloc(1,sizeof(AVFrame));} void av_frame_free(AVFrame**f){free(*f);*f=0;}
int av_image_get_buffer_size(AVPixelFormat,int w,int h,int){return w*h*3;} void*av_malloc(size_t n){return malloc(n);} void av_free(void*p){free(p);}
int av_image_fill_arrays(uint8_t*d[4],int[4],const uint8_t*s,AVPixelFormat,int,int,int){d[0]=(uint8_t*)s;return 0;}
SwsContext*sws_getContext(int,int,AVPixelFormat,int,int,AVPixelFormat,int,SwsFilter*,SwsFilter*,const double*){return (SwsContext*)malloc(8);} void sws_freeContext(SwsContext*p){free(p);}
int sws_scale(SwsContext*,const uint8_t*const*src,const int*,int,int,uint8_t*const*,const int*){ffmpeg_shown=(int)(size_t)src[0]; ffmpeg_conversions++; return 0;}
int av_read_frame(AVFormatContext*,AVPacket*p){ if(next_frame+packets>=ffmpeg_frames) return AVERROR_EOF; p->stream_index=0; return 0; } void av_packet_unref(AVPacket*){} int avcodec_send_packet(AVCodecContext*,const AVPacket*p){ if(p) packets++; else draining=true; return 0; } 
// It holds three packets, like the ones that reorder the frames
int avcodec_receive_frame(AVCodecContext*,AVFrame*f){ if(packets<=(draining?0:3)) return draining?AVERROR_EOF:AVERROR(EAGAIN); packets--; f->data[0]=(uint8_t*)(size_t)next_frame; f->best_effort_timestamp=5000+10*next_frame++; return 0; }

int av_seek_frame(AVFormatContext*,int,int64_t,int){next_frame=0;return 0;} int avformat_seek_file(AVFormatContext*,int,int64_t,int64_t,int64_t,int){return 0;} int av_read_play(AVFormatContext*){return 0;} void avcodec_flush_buffers(AVCodecContext*){packets=0;draining=false;}
}
