#pragma once
#include <Geode/Geode.hpp>
#ifdef WB_FFMPEG_EMBEDDED
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/opt.h>
}
#endif

namespace wb {

// Zero-copy on Windows needs NVENC. Probed once, then cached.
inline bool zeroCopySupported() {
#if defined(GEODE_IS_WINDOWS) && defined(WB_FFMPEG_EMBEDDED)
    static bool const supported = [] {
        auto const* codec = avcodec_find_encoder_by_name("h264_nvenc");
        auto* context = codec ? avcodec_alloc_context3(codec) : nullptr;
        if (!context) return false;
        context->width = 640;
        context->height = 480;
        context->time_base = {1, 30};
        context->bit_rate = 2000000;
        context->pix_fmt = AV_PIX_FMT_YUV420P;
        bool ok = avcodec_open2(context, codec, nullptr) >= 0;
        avcodec_free_context(&context);
        return ok;
    }();
    return supported;
#else
    return true;
#endif
}

// Shows the GPU, the FFmpeg build and which H.264 encoders really open here
inline void showGpuCheck() {
    auto glText = [](GLenum name) {
        auto const* text = reinterpret_cast<char const*>(glGetString(name));
        return std::string(text ? text : "unknown");
    };
    std::string report = fmt::format("GPU: {}\nVendor: {}\nOpenGL: {}\n",
        glText(GL_RENDERER), glText(GL_VENDOR), glText(GL_VERSION));

#ifdef WB_FFMPEG_EMBEDDED
    report += fmt::format("FFmpeg: {}\n\n", av_version_info());

    char const* names[] = {
        "libx264", "h264_nvenc", "h264_amf", "h264_qsv", "h264_mediacodec", "h264_videotoolbox"
    };
    for (std::string name : names) {
        auto const* codec = avcodec_find_encoder_by_name(name.c_str());
        if (!codec) continue; // not part of this platform's build

        auto* context = avcodec_alloc_context3(codec);
        if (!context) continue;
        context->width = 640;
        context->height = 480;
        context->time_base = {1, 30};
        context->bit_rate = 2000000;
        context->pix_fmt = name == "h264_qsv" || name == "h264_mediacodec"
            ? AV_PIX_FMT_NV12 : AV_PIX_FMT_YUV420P;
        if (name == "h264_mediacodec" && context->priv_data)
            av_opt_set(context->priv_data, "ndk_codec", "1", 0);

        bool ok = avcodec_open2(context, codec, nullptr) >= 0;
        avcodec_free_context(&context);
        report += fmt::format("{}: {}\n", name, ok ? "<cg>OK</c>" : "<cr>failed</c>");
    }
#else
    report += "FFmpeg: not embedded in this build\n";
#endif

    geode::log::info("GPU check:\n{}", report);
    FLAlertLayer::create(nullptr, "GPU Check", report, "OK", nullptr, 340.f)->show();
}

}
