#pragma once
#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID) || (defined(WB_FFMPEG_EMBEDDED) && \
    (defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_IOS) || defined(GEODE_IS_MACOS)))
#define WB_ZERO_COPY
#endif
#ifdef GEODE_IS_ANDROID
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <android/native_window.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaMuxer.h>
#include <unistd.h>

// Zero-copy encoder: the level is drawn straight into MediaCodec's input surface.
// Every method must be called on the GL (main) thread.
class SurfaceEncoder {
public:
    bool active = false;

    bool start(int width, int height, int fps, int bitrate, std::string const& path) {
        m_width = width; m_height = height; m_fps = fps; m_frames = 0;
        // API 26+, looked up at runtime because the mod targets API 23
        void* lib = dlopen("libmediandk.so", RTLD_NOW);
        if (!lib) return false;
        auto createSurface = reinterpret_cast<media_status_t (*)(AMediaCodec*, ANativeWindow**)>(
            dlsym(lib, "AMediaCodec_createInputSurface"));
        m_signalEnd = reinterpret_cast<media_status_t (*)(AMediaCodec*)>(
            dlsym(lib, "AMediaCodec_signalEndOfInputStream"));
        m_presentationTime = reinterpret_cast<PFNEGLPRESENTATIONTIMEANDROIDPROC>(
            eglGetProcAddress("eglPresentationTimeANDROID"));
        if (!createSurface || !m_signalEnd || !m_presentationTime) return false;

        m_codec = AMediaCodec_createEncoderByType("video/avc");
        if (!m_codec) return false;
        auto* format = AMediaFormat_new();
        AMediaFormat_setString(format, "mime", "video/avc");
        AMediaFormat_setInt32(format, "width", width);
        AMediaFormat_setInt32(format, "height", height);
        AMediaFormat_setInt32(format, "color-format", 0x7F000789); // Surface
        AMediaFormat_setInt32(format, "bitrate", bitrate);
        AMediaFormat_setInt32(format, "frame-rate", fps);
        AMediaFormat_setInt32(format, "i-frame-interval", 1);
        auto status = AMediaCodec_configure(m_codec, format, nullptr, nullptr, 1);
        AMediaFormat_delete(format);
        if (status != AMEDIA_OK || createSurface(m_codec, &m_window) != AMEDIA_OK ||
            !createEglSurface() || AMediaCodec_start(m_codec) != AMEDIA_OK) {
            release();
            return false;
        }

        m_fd = ::open(path.c_str(), O_CREAT | O_TRUNC | O_RDWR, 0644);
        if (m_fd >= 0) m_muxer = AMediaMuxer_new(m_fd, AMEDIAMUXER_OUTPUT_FORMAT_MPEG_4);
        if (!m_muxer) { release(); return false; }
        active = true;
        return true;
    }

    template <class Draw>
    void frame(Draw&& draw) {
        if (!active) return;
        drain(false);

        auto display = eglGetCurrentDisplay();
        auto oldDraw = eglGetCurrentSurface(EGL_DRAW);
        auto oldRead = eglGetCurrentSurface(EGL_READ);
        auto context = eglGetCurrentContext();
        GLint oldFbo = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFbo);
        if (!eglMakeCurrent(display, m_surface, m_surface, context)) return;

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, m_width, m_height);
        glClear(GL_COLOR_BUFFER_BIT);
        draw();
        m_presentationTime(display, m_surface, m_frames++ * 1000000000LL / m_fps);
        eglSwapBuffers(display, m_surface);

        eglMakeCurrent(display, oldDraw, oldRead, context);
        glBindFramebuffer(GL_FRAMEBUFFER, oldFbo);
        cocos2d::CCDirector::sharedDirector()->setViewport();
    }

    void finish() {
        if (!active) return;
        m_signalEnd(m_codec);
        drain(true);
        release();
    }

private:
    int m_width = 0, m_height = 0, m_fps = 60, m_fd = -1;
    long long m_frames = 0;
    ssize_t m_track = -1;
    AMediaCodec* m_codec = nullptr;
    AMediaMuxer* m_muxer = nullptr;
    ANativeWindow* m_window = nullptr;
    EGLSurface m_surface = EGL_NO_SURFACE;
    media_status_t (*m_signalEnd)(AMediaCodec*) = nullptr;
    PFNEGLPRESENTATIONTIMEANDROIDPROC m_presentationTime = nullptr;

    bool createEglSurface() {
        auto display = eglGetCurrentDisplay();
        EGLint const attributes[] = {
            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, 0x3142 /* recordable */, 1, EGL_NONE
        };
        EGLConfig config;
        EGLint count = 0;
        if (!eglChooseConfig(display, attributes, &config, 1, &count) || !count) return false;
        m_surface = eglCreateWindowSurface(display, config, m_window, nullptr);
        if (m_surface == EGL_NO_SURFACE) return false;

        // The game's context must accept this surface
        auto draw = eglGetCurrentSurface(EGL_DRAW);
        auto read = eglGetCurrentSurface(EGL_READ);
        auto context = eglGetCurrentContext();
        bool ok = eglMakeCurrent(display, m_surface, m_surface, context);
        eglMakeCurrent(display, draw, read, context);
        return ok;
    }

    void drain(bool end) {
        AMediaCodecBufferInfo info;
        int idle = 0;
        while (true) {
            auto index = AMediaCodec_dequeueOutputBuffer(m_codec, &info, end ? 10000 : 0);
            if (index == AMEDIACODEC_INFO_TRY_AGAIN_LATER) {
                if (!end || ++idle > 200) return; // give up after about 2 s
            } else if (index == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
                auto* format = AMediaCodec_getOutputFormat(m_codec);
                m_track = AMediaMuxer_addTrack(m_muxer, format);
                AMediaFormat_delete(format);
                AMediaMuxer_start(m_muxer);
            } else if (index >= 0) {
                size_t size = 0;
                auto* data = AMediaCodec_getOutputBuffer(m_codec, index, &size);
                bool config = info.flags & 2; // codec config is already in the format
                if (data && info.size > 0 && !config && m_track >= 0)
                    AMediaMuxer_writeSampleData(m_muxer, m_track, data, &info);
                bool last = info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM;
                AMediaCodec_releaseOutputBuffer(m_codec, index, false);
                if (last) return;
            }
        }
    }

    void release() {
        active = false;
        if (m_muxer) {
            if (m_track >= 0) AMediaMuxer_stop(m_muxer);
            AMediaMuxer_delete(m_muxer);
        }
        if (m_fd >= 0) ::close(m_fd);
        if (m_surface != EGL_NO_SURFACE) eglDestroySurface(eglGetCurrentDisplay(), m_surface);
        if (m_codec) { AMediaCodec_stop(m_codec); AMediaCodec_delete(m_codec); }
        if (m_window) ANativeWindow_release(m_window);
        m_muxer = nullptr; m_fd = -1; m_surface = EGL_NO_SURFACE;
        m_codec = nullptr; m_window = nullptr; m_track = -1;
    }
};

inline SurfaceEncoder g_surfaceEncoder;
inline bool g_surfaceMode = false;
#elif defined(GEODE_IS_WINDOWS) && defined(WB_FFMPEG_EMBEDDED)
#include "surface_encoder_win.hpp"
#elif (defined(GEODE_IS_IOS) || defined(GEODE_IS_MACOS)) && defined(WB_FFMPEG_EMBEDDED)
#include "surface_encoder_apple.hpp"
#endif
