#include "candilix/videodecoder.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
}

namespace candilix {

namespace {

class FfmpegVideoDecoder : public VideoDecoder {
  public:
    ~FfmpegVideoDecoder() override {
        sws_freeContext(m_pScaler);
        av_frame_free(&m_pFrame);
        av_packet_free(&m_pPacket);
        avcodec_free_context(&m_pCodec);
        avformat_close_input(&m_pFormat);
    }

    bool init(const QString& path) {
        if (avformat_open_input(&m_pFormat, path.toUtf8().constData(), nullptr, nullptr) < 0 ||
                avformat_find_stream_info(m_pFormat, nullptr) < 0) {
            return false;
        }
        const AVCodec* pDecoder = nullptr;
        m_stream = av_find_best_stream(m_pFormat, AVMEDIA_TYPE_VIDEO, -1, -1, &pDecoder, 0);
        if (m_stream < 0 || !pDecoder ||
                (m_pFormat->streams[m_stream]->disposition & AV_DISPOSITION_ATTACHED_PIC)) {
            return false; // no video, or only a cover picture
        }
        m_pCodec = avcodec_alloc_context3(pDecoder);
        avcodec_parameters_to_context(m_pCodec, m_pFormat->streams[m_stream]->codecpar);
        m_pCodec->thread_count = 2;
        m_pFrame = av_frame_alloc();
        m_pPacket = av_packet_alloc();
        return avcodec_open2(m_pCodec, pDecoder, nullptr) >= 0;
    }

    bool read(QImage* pImage, double* pTime) override {
        while (avcodec_receive_frame(m_pCodec, m_pFrame) < 0) {
            if (m_flushing) {
                return false;
            }
            if (av_read_frame(m_pFormat, m_pPacket) < 0) {
                m_flushing = true;
                avcodec_send_packet(m_pCodec, nullptr);
                continue;
            }
            if (m_pPacket->stream_index == m_stream) {
                avcodec_send_packet(m_pCodec, m_pPacket);
            }
            av_packet_unref(m_pPacket);
        }
        const AVStream* pStream = m_pFormat->streams[m_stream];
        const int64_t start = pStream->start_time == AV_NOPTS_VALUE ? 0 : pStream->start_time;
        *pTime = static_cast<double>(m_pFrame->best_effort_timestamp - start) *
                av_q2d(pStream->time_base);
        const QSize size = limitSize(QSize(m_pFrame->width, m_pFrame->height));
        m_pScaler = sws_getCachedContext(m_pScaler,
                m_pFrame->width,
                m_pFrame->height,
                static_cast<AVPixelFormat>(m_pFrame->format),
                size.width(),
                size.height(),
                AV_PIX_FMT_BGRA,
                SWS_FAST_BILINEAR,
                nullptr,
                nullptr,
                nullptr);
        if (!m_pScaler) {
            return false;
        }
        QImage image(size, QImage::Format_RGB32);
        uint8_t* pTarget[] = {image.bits()};
        const int stride[] = {static_cast<int>(image.bytesPerLine())};
        sws_scale(m_pScaler, m_pFrame->data, m_pFrame->linesize, 0, m_pFrame->height, pTarget, stride);
        *pImage = image;
        return true;
    }

    bool seek(double seconds) override {
        const AVStream* pStream = m_pFormat->streams[m_stream];
        const int64_t start = pStream->start_time == AV_NOPTS_VALUE ? 0 : pStream->start_time;
        m_flushing = false;
        avcodec_flush_buffers(m_pCodec);
        return av_seek_frame(m_pFormat,
                       m_stream,
                       start + static_cast<int64_t>(seconds / av_q2d(pStream->time_base)),
                       AVSEEK_FLAG_BACKWARD) >= 0;
    }

  private:
    AVFormatContext* m_pFormat = nullptr;
    AVCodecContext* m_pCodec = nullptr;
    AVFrame* m_pFrame = nullptr;
    AVPacket* m_pPacket = nullptr;
    SwsContext* m_pScaler = nullptr;
    int m_stream = -1;
    bool m_flushing = false;
};

} // namespace

std::unique_ptr<VideoDecoder> VideoDecoder::open(const QString& path) {
    auto pDecoder = std::make_unique<FfmpegVideoDecoder>();
    if (!pDecoder->init(path)) {
        return nullptr;
    }
    return pDecoder;
}

} // namespace candilix
