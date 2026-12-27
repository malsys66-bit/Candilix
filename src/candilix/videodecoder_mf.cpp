#include "candilix/videodecoder.h"

// clang-format off
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <propvarutil.h>
// clang-format on

#include <QDir>
#include <cstring>

namespace candilix {

namespace {

template<typename T>
class Com {
  public:
    Com() = default;
    ~Com() {
        reset();
    }
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    void reset() {
        if (m_p) {
            m_p->Release();
            m_p = nullptr;
        }
    }
    T** put() {
        reset();
        return &m_p;
    }
    T* get() const {
        return m_p;
    }
    T* operator->() const {
        return m_p;
    }

  private:
    T* m_p = nullptr;
};

constexpr DWORD kVideo = static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
constexpr double kTicksPerSecond = 1e7;
constexpr LONGLONG kMaxStart = 2000000; // 0.2 seconds

class MediaFoundationVideoDecoder : public VideoDecoder {
  public:
    MediaFoundationVideoDecoder() {
        m_com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
        m_started = SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_LITE));
    }
    ~MediaFoundationVideoDecoder() override {
        m_reader.reset();
        if (m_started) {
            MFShutdown();
        }
        if (m_com) {
            CoUninitialize();
        }
    }

    bool init(const QString& path) {
        if (!m_started) {
            return false;
        }
        Com<IMFAttributes> attributes;
        if (FAILED(MFCreateAttributes(attributes.put(), 1)) ||
                FAILED(attributes->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE))) {
            return false;
        }
        const std::wstring name = QDir::toNativeSeparators(path).toStdWString();
        if (FAILED(MFCreateSourceReaderFromURL(name.c_str(), attributes.get(), m_reader.put()))) {
            return false;
        }
        // The deck plays the sound, so only the pictures are read here.
        m_reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
        if (FAILED(m_reader->SetStreamSelection(kVideo, TRUE))) {
            return false;
        }
        // Ready-made colours if Windows offers them, else the NV12 that every
        // video decoder gives, converted below
        return (setFormat(MFVideoFormat_RGB32) || setFormat(MFVideoFormat_NV12)) && updateFormat();
    }

    bool read(QImage* pImage, double* pTime) override {
        // Some reads only report a change or a gap, without a picture
        for (int attempt = 0; attempt < 500; ++attempt) {
            DWORD flags = 0;
            LONGLONG time = 0;
            Com<IMFSample> sample;
            if (FAILED(m_reader->ReadSample(kVideo, 0, nullptr, &flags, &time, sample.put())) ||
                    (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_ENDOFSTREAM)) != 0) {
                return false;
            }
            if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0 && !updateFormat()) {
                return false;
            }
            if (!sample.get()) {
                continue;
            }
            if (m_start < 0) {
                // Many MP4 files begin a few pictures late; the sound does not
                m_start = time >= 0 && time < kMaxStart ? time : 0;
            }
            *pTime = static_cast<double>(time - m_start) / kTicksPerSecond;
            return copy(sample.get(), pImage);
        }
        return false;
    }

    bool seek(double seconds) override {
        PROPVARIANT position;
        PropVariantInit(&position);
        position.vt = VT_I8;
        position.hVal.QuadPart = static_cast<LONGLONG>(qMax(0.0, seconds) * kTicksPerSecond) +
                qMax<LONGLONG>(0, m_start);
        return SUCCEEDED(m_reader->SetCurrentPosition(GUID_NULL, position));
    }

  private:
    bool setFormat(const GUID& format) {
        Com<IMFMediaType> type;
        return SUCCEEDED(MFCreateMediaType(type.put())) &&
                SUCCEEDED(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video)) &&
                SUCCEEDED(type->SetGUID(MF_MT_SUBTYPE, format)) &&
                SUCCEEDED(m_reader->SetCurrentMediaType(kVideo, nullptr, type.get()));
    }

    bool updateFormat() {
        Com<IMFMediaType> type;
        UINT32 width = 0;
        UINT32 height = 0;
        GUID format{};
        if (FAILED(m_reader->GetCurrentMediaType(kVideo, type.put())) ||
                FAILED(MFGetAttributeSize(type.get(), MF_MT_FRAME_SIZE, &width, &height)) ||
                width == 0 || height == 0 || width > 16384 || height > 16384 ||
                FAILED(type->GetGUID(MF_MT_SUBTYPE, &format))) {
            return false;
        }
        m_nv12 = IsEqualGUID(format, MFVideoFormat_NV12) != FALSE;
        m_size = QSize(static_cast<int>(width), static_cast<int>(height));
        UINT32 stride = 0;
        // A negative stride means that the picture is stored bottom up
        UINT32 matrix = 0;
        m_bt709 = SUCCEEDED(type->GetUINT32(MF_MT_YUV_MATRIX, &matrix)) && matrix != 0
                ? matrix != MFVideoTransferMatrix_BT601
                : height >= 720; // the custom for files that don't say
        m_stride = SUCCEEDED(type->GetUINT32(MF_MT_DEFAULT_STRIDE, &stride))
                ? static_cast<INT32>(stride)
                : static_cast<INT32>(m_nv12 ? width : width * 4);
        m_visible = QRect(QPoint(0, 0), m_size);
        // 1080p is stored as 1088 lines; the extra ones must not be shown
        MFVideoArea area{};
        if (SUCCEEDED(type->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE,
                    reinterpret_cast<UINT8*>(&area),
                    sizeof(area),
                    nullptr))) {
            const QRect visible(area.OffsetX.value, area.OffsetY.value, area.Area.cx, area.Area.cy);
            if (!visible.isEmpty() && m_visible.contains(visible)) {
                m_visible = visible;
            }
        }
        return true;
    }

    bool copy(IMFSample* pSample, QImage* pImage) {
        Com<IMFMediaBuffer> buffer;
        BYTE* pData = nullptr;
        DWORD length = 0;
        if (FAILED(pSample->ConvertToContiguousBuffer(buffer.put())) ||
                FAILED(buffer->Lock(&pData, nullptr, &length))) {
            return false;
        }
        if (m_nv12) {
            const bool converted = convert(pData, length, pImage);
            buffer->Unlock();
            return converted;
        }
        const qint64 stride = qAbs(static_cast<qint64>(m_stride));
        const bool complete = stride >= m_size.width() * 4LL &&
                static_cast<qint64>(length) >= stride * (m_size.height() - 1) + m_size.width() * 4LL;
        if (complete) {
            QImage image(m_visible.size(), QImage::Format_RGB32);
            for (int y = 0; y < image.height(); ++y) {
                const int row = m_visible.top() + y;
                const qint64 line = m_stride < 0 ? m_size.height() - 1 - row : row;
                std::memcpy(image.scanLine(y),
                        pData + line * stride + m_visible.left() * 4LL,
                        static_cast<size_t>(image.width()) * 4);
            }
            const QSize size = limitSize(image.size());
            *pImage = size == image.size()
                    ? image
                    : image.scaled(size, Qt::IgnoreAspectRatio, Qt::FastTransformation);
        }
        buffer->Unlock();
        return complete;
    }

    /// NV12: a full size plane of brightness, then a half size plane of colour
    bool convert(const BYTE* pData, DWORD length, QImage* pImage) const {
        const qint64 stride = m_stride;
        // The colour plane starts after all stored lines, also the hidden ones
        const qint64 lines = stride > 0 ? static_cast<qint64>(length) * 2 / 3 / stride : 0;
        if (stride < m_size.width() || lines < m_size.height()) {
            return false;
        }
        const QSize size = limitSize(m_visible.size());
        const int rv = m_bt709 ? 459 : 409;
        const int gu = m_bt709 ? 55 : 100;
        const int gv = m_bt709 ? 136 : 208;
        const int bu = m_bt709 ? 541 : 516;
        const auto clip = [](int value) {
            return static_cast<BYTE>(value < 0 ? 0 : value > 0xFFFF ? 0xFF : value >> 8);
        };
        QImage image(size, QImage::Format_RGB32);
        for (int y = 0; y < size.height(); ++y) {
            const qint64 row = m_visible.top() +
                    static_cast<qint64>(y) * m_visible.size().height() / size.height();
            const BYTE* pLuma = pData + row * stride;
            const BYTE* pChroma = pData + (lines + row / 2) * stride;
            BYTE* pOut = image.scanLine(y);
            for (int x = 0; x < size.width(); ++x) {
                const int column = m_visible.left() +
                        static_cast<int>(static_cast<qint64>(x) * m_visible.size().width() /
                                size.width());
                const int c = 298 * (pLuma[column] - 16) + 128;
                const int u = pChroma[column & ~1] - 128;
                const int v = pChroma[column | 1] - 128;
                *pOut++ = clip(c + bu * u);
                *pOut++ = clip(c - gu * u - gv * v);
                *pOut++ = clip(c + rv * v);
                *pOut++ = 0xFF;
            }
        }
        *pImage = image;
        return true;
    }

    Com<IMFSourceReader> m_reader;
    QSize m_size;
    QRect m_visible;
    INT32 m_stride = 0;
    LONGLONG m_start = -1;
    bool m_nv12 = false;
    bool m_bt709 = false;
    bool m_com = false;
    bool m_started = false;
};

} // namespace

std::unique_ptr<VideoDecoder> VideoDecoder::open(const QString& path) {
    auto pDecoder = std::make_unique<MediaFoundationVideoDecoder>();
    if (!pDecoder->init(path)) {
        return nullptr;
    }
    return pDecoder;
}

} // namespace candilix
