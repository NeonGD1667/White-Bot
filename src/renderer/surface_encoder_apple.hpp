#pragma once
// Zero-copy on macOS / iOS: the level is drawn into a VideoToolbox CVPixelBuffer.
// Every method must be called on the GL (main) thread.
// Apple's Carbon headers declare their own CommentType, which clashes with GD's enum
#pragma push_macro("CommentType")
#undef CommentType
#define CommentType WbAppleCommentType
#include <CoreVideo/CoreVideo.h>
#ifdef GEODE_IS_IOS
#include <CoreVideo/CVOpenGLESTextureCache.h>
#include <objc/message.h>
#include <objc/runtime.h>
#else
#include <CoreVideo/CVOpenGLTextureCache.h>
#include <OpenGL/OpenGL.h>
#endif
#pragma pop_macro("CommentType")
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/hwcontext.h>
}

class SurfaceEncoder {
    AVBufferRef* m_device = nullptr;
    AVBufferRef* m_frames = nullptr;
    AVCodecContext* m_codec = nullptr;
    AVFormatContext* m_format = nullptr;
    AVStream* m_stream = nullptr;
    AVFrame* m_frame = nullptr;
    AVPacket* m_packet = nullptr;
#ifdef GEODE_IS_IOS
    CVOpenGLESTextureCacheRef m_cache = nullptr;
#else
    CVOpenGLTextureCacheRef m_cache = nullptr;
#endif
    GLuint m_fbo = 0;
    int m_width = 0, m_height = 0;
    long long m_pts = 0;

public:
    bool active = false;

    bool start(int width, int height, int fps, int bitrate, std::string const& path) {
        m_width = width; m_height = height; m_pts = 0;
        if (!open(fps, bitrate, path)) { release(); return false; }
        active = true;
        return true;
    }

    template <class Draw>
    void frame(Draw&& draw) {
        if (!active || av_hwframe_get_buffer(m_frames, m_frame, 0) < 0) return;
        auto buffer = reinterpret_cast<CVPixelBufferRef>(m_frame->data[3]);
        if (render(buffer, draw)) {
            m_frame->pts = m_pts++;
            encode(m_frame);
        }
        av_frame_unref(m_frame);
    }

    void finish() {
        if (!active) return;
        encode(nullptr);
        av_write_trailer(m_format);
        release();
    }

private:
    // Wraps the pixel buffer in a GL texture and draws the level into it
    template <class Draw>
    bool render(CVPixelBufferRef buffer, Draw&& draw) {
#ifdef GEODE_IS_IOS
        CVOpenGLESTextureRef texture = nullptr;
        if (CVOpenGLESTextureCacheCreateTextureFromImage(
                kCFAllocatorDefault, m_cache, buffer, nullptr, GL_TEXTURE_2D, GL_RGBA,
                m_width, m_height, 0x80E1 /* BGRA */, GL_UNSIGNED_BYTE, 0, &texture))
            return false;
        GLenum target = CVOpenGLESTextureGetTarget(texture);
        GLuint name = CVOpenGLESTextureGetName(texture);
#else
        CVOpenGLTextureRef texture = nullptr;
        if (CVOpenGLTextureCacheCreateTextureFromImage(
                kCFAllocatorDefault, m_cache, buffer, nullptr, &texture))
            return false;
        GLenum target = CVOpenGLTextureGetTarget(texture);
        GLuint name = CVOpenGLTextureGetName(texture);
#endif
        GLint oldFbo = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, target, name, 0);
        bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        if (ok) {
            glViewport(0, 0, m_width, m_height);
            glClear(GL_COLOR_BUFFER_BIT);
            // GL is bottom-up, video is top-down: draw mirrored vertically
            kmGLMatrixMode(KM_GL_PROJECTION);
            kmGLPushMatrix();
            kmMat4 projection;
            kmGLGetMatrix(KM_GL_PROJECTION, &projection);
            for (int k : {1, 5, 9, 13}) // the Y row (column-major)
                projection.mat[k] = -projection.mat[k];
            kmGLLoadIdentity();
            kmGLMultMatrix(&projection);
            kmGLMatrixMode(KM_GL_MODELVIEW);
            draw();
            kmGLMatrixMode(KM_GL_PROJECTION);
            kmGLPopMatrix();
            kmGLMatrixMode(KM_GL_MODELVIEW);
            glFinish(); // the GPU must be done before the encoder reads
        }
        glBindFramebuffer(GL_FRAMEBUFFER, oldFbo);
        cocos2d::CCDirector::sharedDirector()->setViewport();
        CFRelease(texture);
#ifdef GEODE_IS_IOS
        CVOpenGLESTextureCacheFlush(m_cache, 0);
#else
        CVOpenGLTextureCacheFlush(m_cache, 0);
#endif
        return ok;
    }

    bool open(int fps, int bitrate, std::string const& path) {
#ifdef GEODE_IS_IOS
        auto send = reinterpret_cast<void* (*)(Class, SEL)>(objc_msgSend);
        void* context = send(objc_getClass("EAGLContext"), sel_registerName("currentContext"));
        if (!context || CVOpenGLESTextureCacheCreate(
                kCFAllocatorDefault, nullptr, reinterpret_cast<CVEAGLContext>(context), nullptr, &m_cache))
            return false;
#else
        auto context = CGLGetCurrentContext();
        if (!context || CVOpenGLTextureCacheCreate(
                kCFAllocatorDefault, nullptr, context, CGLGetPixelFormat(context), nullptr, &m_cache))
            return false;
#endif
        if (av_hwdevice_ctx_create(&m_device, AV_HWDEVICE_TYPE_VIDEOTOOLBOX, nullptr, nullptr, 0) < 0)
            return false;
        m_frames = av_hwframe_ctx_alloc(m_device);
        if (!m_frames) return false;
        auto* frames = reinterpret_cast<AVHWFramesContext*>(m_frames->data);
        frames->format = AV_PIX_FMT_VIDEOTOOLBOX;
        frames->sw_format = AV_PIX_FMT_BGRA;
        frames->width = m_width; frames->height = m_height;
        if (av_hwframe_ctx_init(m_frames) < 0) return false;

        auto const* codec = avcodec_find_encoder_by_name("h264_videotoolbox");
        if (!codec) return false;
        if (avformat_alloc_output_context2(&m_format, nullptr, "mp4", path.c_str()) < 0) return false;
        m_codec = avcodec_alloc_context3(codec);
        m_codec->width = m_width; m_codec->height = m_height;
        m_codec->pix_fmt = AV_PIX_FMT_VIDEOTOOLBOX;
        m_codec->time_base = {1, fps};
        m_codec->framerate = {fps, 1};
        m_codec->bit_rate = bitrate;
        m_codec->gop_size = fps * 2;
        m_codec->hw_frames_ctx = av_buffer_ref(m_frames);
        if (m_format->oformat->flags & AVFMT_GLOBALHEADER)
            m_codec->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
        if (avcodec_open2(m_codec, codec, nullptr) < 0) return false;

        m_stream = avformat_new_stream(m_format, nullptr);
        if (!m_stream) return false;
        m_stream->time_base = m_codec->time_base;
        avcodec_parameters_from_context(m_stream->codecpar, m_codec);
        if (avio_open(&m_format->pb, path.c_str(), AVIO_FLAG_WRITE) < 0) return false;
        if (avformat_write_header(m_format, nullptr) < 0) return false;
        m_frame = av_frame_alloc();
        m_packet = av_packet_alloc();
        glGenFramebuffers(1, &m_fbo);
        return true;
    }

    void encode(AVFrame* frame) {
        if (avcodec_send_frame(m_codec, frame) < 0) return;
        while (avcodec_receive_packet(m_codec, m_packet) == 0) {
            av_packet_rescale_ts(m_packet, m_codec->time_base, m_stream->time_base);
            m_packet->stream_index = m_stream->index;
            av_interleaved_write_frame(m_format, m_packet);
            av_packet_unref(m_packet);
        }
    }

    void release() {
        active = false;
        if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
        if (m_cache) CFRelease(m_cache);
        av_frame_free(&m_frame);
        av_packet_free(&m_packet);
        avcodec_free_context(&m_codec);
        if (m_format) { avio_closep(&m_format->pb); avformat_free_context(m_format); }
        av_buffer_unref(&m_frames);
        av_buffer_unref(&m_device);
        m_fbo = 0; m_cache = nullptr; m_format = nullptr; m_stream = nullptr;
    }
};

inline SurfaceEncoder g_surfaceEncoder;
inline bool g_surfaceMode = false;
