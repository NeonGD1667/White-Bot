#pragma once
// Zero-copy on Windows (NVIDIA only): GL texture -> CUDA frame -> NVENC.
// Every method must be called on the GL (main) thread.
#include <windows.h>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/hwcontext.h>
#include <libavutil/opt.h>
}

class SurfaceEncoder {
    struct Copy2D {
        size_t srcX, srcY; int srcType; void const* srcHost; unsigned long long srcDevice;
        void* srcArray; size_t srcPitch;
        size_t dstX, dstY; int dstType; void* dstHost; unsigned long long dstDevice;
        void* dstArray; size_t dstPitch;
        size_t widthBytes, height;
    };
    int (__stdcall* push)(void*) = nullptr;
    int (__stdcall* pop)(void**) = nullptr;
    int (__stdcall* registerImage)(void**, unsigned, unsigned, unsigned) = nullptr;
    int (__stdcall* unregister)(void*) = nullptr;
    int (__stdcall* mapRes)(unsigned, void**, void*) = nullptr;
    int (__stdcall* unmapRes)(unsigned, void**, void*) = nullptr;
    int (__stdcall* getArray)(void**, void*, unsigned, unsigned) = nullptr;
    int (__stdcall* copy)(Copy2D const*) = nullptr;
    void (APIENTRY* blit)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum) = nullptr;

    AVBufferRef* m_device = nullptr;
    AVBufferRef* m_frames = nullptr;
    AVCodecContext* m_codec = nullptr;
    AVFormatContext* m_format = nullptr;
    AVStream* m_stream = nullptr;
    AVFrame* m_frame = nullptr;
    AVPacket* m_packet = nullptr;
    void* m_cuda = nullptr;
    void* m_resource = nullptr;
    GLuint m_tex[2] = {}, m_fbo[2] = {};
    int m_width = 0, m_height = 0;
    long long m_pts = 0;
    bool m_header = false;

    template <class T> static bool load(HMODULE lib, T& fn, char const* name) {
        fn = reinterpret_cast<T>(GetProcAddress(lib, name));
        return fn != nullptr;
    }

public:
    bool active = false;

    bool start(int width, int height, int fps, int bitrate, std::string const& path) {
        m_width = width; m_height = height; m_pts = 0;
        HMODULE lib = LoadLibraryA("nvcuda.dll");
        blit = reinterpret_cast<decltype(blit)>(wglGetProcAddress("glBlitFramebuffer"));
        if (!lib || !blit || !load(lib, push, "cuCtxPushCurrent_v2") || !load(lib, pop, "cuCtxPopCurrent_v2") ||
            !load(lib, registerImage, "cuGraphicsGLRegisterImage") ||
            !load(lib, unregister, "cuGraphicsUnregisterResource") ||
            !load(lib, mapRes, "cuGraphicsMapResources") || !load(lib, unmapRes, "cuGraphicsUnmapResources") ||
            !load(lib, getArray, "cuGraphicsSubResourceGetMappedArray") || !load(lib, copy, "cuMemcpy2D_v2"))
            return false;
        if (!open(fps, bitrate, path)) { release(); return false; }
        active = true;
        return true;
    }

    template <class Draw>
    void frame(Draw&& draw) {
        if (!active) return;
        GLint oldFbo = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo[0]);
        glViewport(0, 0, m_width, m_height);
        glClear(GL_COLOR_BUFFER_BIT);
        draw();
        // GL is bottom-up, video is top-down: flip on the GPU
        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo[0]);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_fbo[1]);
        blit(0, 0, m_width, m_height, 0, m_height, m_width, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, oldFbo);
        cocos2d::CCDirector::sharedDirector()->setViewport();

        if (av_hwframe_get_buffer(m_frames, m_frame, 0) < 0) return;
        void* popped = nullptr;
        void* array = nullptr;
        bool ok = false;
        push(m_cuda);
        if (mapRes(1, &m_resource, nullptr) == 0) {
            if (getArray(&array, m_resource, 0, 0) == 0) {
                Copy2D c{};
                c.srcType = 3; c.srcArray = array;                 // array
                c.dstType = 2;                                     // device memory
                c.dstDevice = reinterpret_cast<unsigned long long>(m_frame->data[0]);
                c.dstPitch = m_frame->linesize[0];
                c.widthBytes = static_cast<size_t>(m_width) * 4; c.height = m_height;
                ok = copy(&c) == 0;
            }
            unmapRes(1, &m_resource, nullptr);
        }
        pop(&popped);
        if (ok) {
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
    bool open(int fps, int bitrate, std::string const& path) {
        if (av_hwdevice_ctx_create(&m_device, AV_HWDEVICE_TYPE_CUDA, nullptr, nullptr, 0) < 0) return false;
        // cuda_ctx is the first field of AVCUDADeviceContext
        auto* device = reinterpret_cast<AVHWDeviceContext*>(m_device->data);
        m_cuda = *static_cast<void**>(device->hwctx);

        m_frames = av_hwframe_ctx_alloc(m_device);
        if (!m_frames) return false;
        auto* frames = reinterpret_cast<AVHWFramesContext*>(m_frames->data);
        frames->format = AV_PIX_FMT_CUDA;
        frames->sw_format = AV_PIX_FMT_0BGR32; // RGBA byte order
        frames->width = m_width; frames->height = m_height;
        if (av_hwframe_ctx_init(m_frames) < 0) return false;

        auto const* codec = avcodec_find_encoder_by_name("h264_nvenc");
        if (!codec) return false;
        if (avformat_alloc_output_context2(&m_format, nullptr, "mp4", path.c_str()) < 0) return false;
        m_codec = avcodec_alloc_context3(codec);
        m_codec->width = m_width; m_codec->height = m_height;
        m_codec->pix_fmt = AV_PIX_FMT_CUDA;
        m_codec->time_base = {1, fps};
        m_codec->framerate = {fps, 1};
        m_codec->bit_rate = bitrate;
        m_codec->gop_size = fps * 2;
        m_codec->hw_frames_ctx = av_buffer_ref(m_frames);
        if (m_format->oformat->flags & AVFMT_GLOBALHEADER)
            m_codec->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
        if (avcodec_open2(m_codec, codec, nullptr) < 0) return false; // no NVENC on this GPU

        m_stream = avformat_new_stream(m_format, nullptr);
        if (!m_stream) return false;
        m_stream->time_base = m_codec->time_base;
        avcodec_parameters_from_context(m_stream->codecpar, m_codec);
        if (avio_open(&m_format->pb, path.c_str(), AVIO_FLAG_WRITE) < 0) return false;
        if (avformat_write_header(m_format, nullptr) < 0) return false;
        m_header = true;
        m_frame = av_frame_alloc();
        m_packet = av_packet_alloc();

        GLint oldFbo = 0, oldTex = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFbo);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTex);
        glGenTextures(2, m_tex);
        glGenFramebuffers(2, m_fbo);
        bool complete = true;
        for (int i = 0; i < 2; ++i) {
            glBindTexture(GL_TEXTURE_2D, m_tex[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER, m_fbo[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_tex[i], 0);
            complete = complete && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        }
        glBindTexture(GL_TEXTURE_2D, oldTex);
        glBindFramebuffer(GL_FRAMEBUFFER, oldFbo);
        if (!complete) return false;

        void* popped = nullptr;
        push(m_cuda);
        bool ok = registerImage(&m_resource, m_tex[1], GL_TEXTURE_2D, 1 /* read only */) == 0;
        pop(&popped);
        return ok; // fails if the game is not running on the NVIDIA GPU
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
        if (m_resource) {
            void* popped = nullptr;
            push(m_cuda); unregister(m_resource); pop(&popped);
        }
        if (m_fbo[0]) glDeleteFramebuffers(2, m_fbo);
        if (m_tex[0]) glDeleteTextures(2, m_tex);
        av_frame_free(&m_frame);
        av_packet_free(&m_packet);
        avcodec_free_context(&m_codec);
        if (m_format) { avio_closep(&m_format->pb); avformat_free_context(m_format); }
        av_buffer_unref(&m_frames);
        av_buffer_unref(&m_device);
        m_resource = nullptr; m_format = nullptr; m_stream = nullptr; m_header = false;
        m_tex[0] = m_tex[1] = 0; m_fbo[0] = m_fbo[1] = 0;
    }
};

inline SurfaceEncoder g_surfaceEncoder;
inline bool g_surfaceMode = false;
