#include "CoinEngine.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

#pragma managed(push, off)
#include <onnxruntime_cxx_api.h>

// ---------------------------------------------------------------------------
// best.pt = YOLO26s-seg (end2end), names: {0:'10B', 1:'1B', 2:'2B', 3:'5B'}
// ONNX output0 = [1, 300, 6(+32 mask coeffs)] : x1, y1, x2, y2, conf, class, ...
// ---------------------------------------------------------------------------
static int MapToTargetDenom(int rawClassId) {
    switch (rawClassId) {
    case 0: return 10;
    case 1: return 1;
    case 2: return 2;   // 2 baht: drawn in gray, not counted
    case 3: return 5;
    default: return -1;
    }
}

// Minimum confidence. Higher = fewer false detections (try 0.40 - 0.70)
static constexpr float kMinConf = 0.50f;
static constexpr int kNumClasses = 4;   // 10B, 1B, 2B, 5B

typedef CoinBox NativeBoxDet;

struct NativeDetResult {
    bool success = false;
    std::string message = "";
    std::vector<NativeBoxDet> boxes;
};

struct LetterboxInfo {
    float scale = 1.0f;
    float padX = 0.0f;
    float padY = 0.0f;
};

static float NativeIoU(const NativeBoxDet& a, const NativeBoxDet& b) {
    float xx1 = std::max(a.x1, b.x1);
    float yy1 = std::max(a.y1, b.y1);
    float xx2 = std::min(a.x2, b.x2);
    float yy2 = std::min(a.y2, b.y2);
    float w = std::max(0.0f, xx2 - xx1);
    float h = std::max(0.0f, yy2 - yy1);
    float inter = w * h;
    float areaA = std::max(0.0f, a.x2 - a.x1) * std::max(0.0f, a.y2 - a.y1);
    float areaB = std::max(0.0f, b.x2 - b.x1) * std::max(0.0f, b.y2 - b.y1);
    float denom = areaA + areaB - inter;
    return (denom <= 0.0f) ? 0.0f : (inter / denom);
}

static std::vector<int> NativeApplyNMS(const std::vector<NativeBoxDet>& boxes, float iouThresh) {
    std::vector<int> order(boxes.size());
    for (size_t i = 0; i < boxes.size(); ++i) order[i] = static_cast<int>(i);

    std::sort(order.begin(), order.end(), [&boxes](int i, int j) {
        return boxes[i].score > boxes[j].score;
        });

    std::vector<bool> removed(boxes.size(), false);
    std::vector<int> keep;

    for (size_t i = 0; i < order.size(); ++i) {
        int idxA = order[i];
        if (removed[idxA]) continue;
        keep.push_back(idxA);

        for (size_t j = i + 1; j < order.size(); ++j) {
            int idxB = order[j];
            if (removed[idxB]) continue;
            if (NativeIoU(boxes[idxA], boxes[idxB]) > iouThresh) {
                removed[idxB] = true;
            }
        }
    }
    return keep;
}

static int g_intraThreads = 4;   // set before the session is created

// Create the ONNX session once and reuse it; read the input size from the model.
struct OrtHolder {
    Ort::Env env{ ORT_LOGGING_LEVEL_WARNING, "CoinDetector" };
    std::unique_ptr<Ort::Session> session;
    std::wstring path;
    int inW = 640, inH = 640;
};

static OrtHolder& GetOrt() {
    static OrtHolder h;
    return h;
}

static bool EnsureSession(const std::wstring& modelPath, int& inW, int& inH, std::string& err) {
    try {
        OrtHolder& h = GetOrt();
        if (!h.session || h.path != modelPath) {
            Ort::SessionOptions opt;
            opt.SetIntraOpNumThreads(g_intraThreads);
            opt.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
            h.session.reset(new Ort::Session(h.env, modelPath.c_str(), opt));
            h.path = modelPath;

            Ort::TypeInfo ti = h.session->GetInputTypeInfo(0);
            auto shape = ti.GetTensorTypeAndShapeInfo().GetShape();
            h.inH = (shape.size() == 4 && shape[2] > 0) ? static_cast<int>(shape[2]) : 640;
            h.inW = (shape.size() == 4 && shape[3] > 0) ? static_cast<int>(shape[3]) : 640;
        }
        inW = h.inW;
        inH = h.inH;
        return true;
    }
    catch (const std::exception& ex) {
        err = ex.what();
        return false;
    }
}

static NativeDetResult RunYoloOnnxNative(
    const float* chwData,
    int inputW,
    int inputH,
    int origW,
    int origH,
    const LetterboxInfo& lb,
    float confThreshold
) {
    NativeDetResult out;
    try {
        OrtHolder& h = GetOrt();

        std::vector<int64_t> inputShape = { 1, 3, inputH, inputW };
        Ort::MemoryInfo memInfo = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
            memInfo,
            const_cast<float*>(chwData),
            static_cast<size_t>(3) * inputH * inputW,
            inputShape.data(),
            inputShape.size()
        );

        Ort::AllocatorWithDefaultOptions allocator;
        auto inputName = h.session->GetInputNameAllocated(0, allocator);
        auto outputName = h.session->GetOutputNameAllocated(0, allocator);
        const char* inputNames[] = { inputName.get() };
        const char* outputNames[] = { outputName.get() };

        auto outputTensors = h.session->Run(
            Ort::RunOptions{ nullptr }, inputNames, &inputTensor, 1, outputNames, 1
        );

        auto outShape = outputTensors[0].GetTensorTypeAndShapeInfo().GetShape();
        if (outShape.size() != 3) {
            out.success = false;
            out.message = "Unexpected ONNX output rank.";
            return out;
        }

        const int d1 = static_cast<int>(outShape[1]);
        const int d2 = static_cast<int>(outShape[2]);
        const float* raw = outputTensors[0].GetTensorData<float>();

        // Supported layouts:
        //  A) end2end : [1, N, K]  K = 6 (+32 seg): x1,y1,x2,y2,conf,class,...   (N > K)
        //  B) standard: [1, K, A]  K = 4+nc (+32 seg): cx,cy,w,h,class scores,... (A > K)
        const bool isEnd2End = (d1 > d2 && d2 >= 6 && d2 <= 64);
        const bool isStandard = (d2 > d1 && d1 >= 4 + kNumClasses && d1 <= 64);
        if (!isEnd2End && !isStandard) {
            out.success = false;
            out.message = "Unexpected ONNX output shape: [" + std::to_string(d1) + ", " +
                std::to_string(d2) + "]. Expected [N,6+] (end2end) or [4+nc+..., 8400].";
            return out;
        }

        const float minBoxW = static_cast<float>(origW) * 0.03f;
        const float minBoxH = static_cast<float>(origH) * 0.03f;

        std::vector<NativeBoxDet> candidates;

        // x1,y1,x2,y2 are in model-input pixel space
        auto addCandidate = [&](float x1, float y1, float x2, float y2, float score, int cls) {
            int denom = MapToTargetDenom(cls);
            if (denom < 0) return;

            // In case the model returns normalized coordinates
            if (x2 <= 1.5f && y2 <= 1.5f) {
                x1 *= static_cast<float>(inputW);
                x2 *= static_cast<float>(inputW);
                y1 *= static_cast<float>(inputH);
                y2 *= static_cast<float>(inputH);
            }

            // Back to original image coordinates
            x1 = (x1 - lb.padX) / lb.scale;
            x2 = (x2 - lb.padX) / lb.scale;
            y1 = (y1 - lb.padY) / lb.scale;
            y2 = (y2 - lb.padY) / lb.scale;

            x1 = std::max(0.0f, x1);
            y1 = std::max(0.0f, y1);
            x2 = std::min(static_cast<float>(origW), x2);
            y2 = std::min(static_cast<float>(origH), y2);

            float w = x2 - x1;
            float hgt = y2 - y1;
            if (w < minBoxW || hgt < minBoxH) return;

            // Coins are roughly circular
            float aspect = w / std::max(1.0f, hgt);
            if (aspect < 0.60f || aspect > 1.70f) return;

            NativeBoxDet det;
            det.x1 = x1;
            det.y1 = y1;
            det.x2 = x2;
            det.y2 = y2;
            det.score = score;
            det.rawClassId = cls;
            det.mappedDenom = denom;
            det.diameter = 0.5f * (w + hgt);
            candidates.push_back(det);
            };

        if (isEnd2End) {
            for (int i = 0; i < d1; ++i) {
                const float* r = raw + static_cast<size_t>(i) * d2;
                float score = r[4];
                if (score < confThreshold) continue;
                addCandidate(r[0], r[1], r[2], r[3], score,
                    static_cast<int>(std::lround(r[5])));
            }
        }
        else {
            for (int a = 0; a < d2; ++a) {
                float best = 0.0f;
                int cls = -1;
                for (int c = 0; c < kNumClasses; ++c) {
                    float sc = raw[static_cast<size_t>(4 + c) * d2 + a];
                    if (sc > best) { best = sc; cls = c; }
                }
                if (cls < 0 || best < confThreshold) continue;

                float cx = raw[0 * static_cast<size_t>(d2) + a];
                float cy = raw[1 * static_cast<size_t>(d2) + a];
                float bw = raw[2 * static_cast<size_t>(d2) + a];
                float bh = raw[3 * static_cast<size_t>(d2) + a];
                addCandidate(cx - bw * 0.5f, cy - bh * 0.5f, cx + bw * 0.5f, cy + bh * 0.5f, best, cls);
            }
        }

        // Class-agnostic NMS: one coin gets one label only
        std::vector<int> keepIndices = NativeApplyNMS(candidates, 0.50f);
        for (int idx : keepIndices) {
            out.boxes.push_back(candidates[idx]);
        }

        out.success = true;
        out.message = out.boxes.empty()
            ? "No coin found above the confidence threshold."
            : "Detection completed successfully.";
    }
    catch (const std::exception& ex) {
        out.success = false;
        out.message = ex.what();
    }
    return out;
}
#pragma managed(pop)

using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Imaging;
using namespace System::Net;
using namespace System::IO;
using namespace System::Collections::Generic;
using namespace System::Threading;

ref class StreamReaderState {
public:
    static Object^ SyncLock = gcnew Object();
    static volatile bool IsRunning = false;
    static volatile int Generation = 0;          // bumps on every (re)start so old workers can't touch new state
    static String^ Url = nullptr;
    static Thread^ WorkerThread = nullptr;
    static Bitmap^ LatestFrame = nullptr;
    static String^ LastError = L"";
    static String^ ContentType = L"";
    static long long TotalBytes = 0;
    static WebResponse^ ActiveResp = nullptr;    // closed by Stop to abort a blocking Read
    static ManualResetEvent^ FirstFrameEvent = gcnew ManualResetEvent(false);
};

static Bitmap^ DecodeJpegBytes(array<Byte>^ buf, int start, int eoiIndex) {
    int frameLen = (eoiIndex + 2) - start;
    if (frameLen <= 500) return nullptr;
    try {
        MemoryStream^ ms = gcnew MemoryStream(buf, start, frameLen);
        Image^ img = Image::FromStream(ms);
        Bitmap^ bmp = gcnew Bitmap(img);
        delete img;
        delete ms;
        return bmp;
    }
    catch (Exception^) {
        return nullptr;
    }
}

static int FindMarker(array<Byte>^ b, int from, int len, Byte second) {
    for (int i = from; i < len - 1; ++i) {
        if (b[i] == 0xFF && b[i + 1] == second) return i;
    }
    return -1;
}

static void StreamWorkerLoop() {
    const int myGen = StreamReaderState::Generation;
    WebResponse^ resp = nullptr;
    Stream^ stream = nullptr;

    try {
        HttpWebRequest^ req = dynamic_cast<HttpWebRequest^>(WebRequest::Create(StreamReaderState::Url));
        req->UserAgent = L"Mozilla/5.0";
        req->KeepAlive = false;
        req->Timeout = 8000;
        req->ReadWriteTimeout = 8000;

        resp = req->GetResponse();
        if (myGen != StreamReaderState::Generation) return;
        StreamReaderState::ActiveResp = resp;
        StreamReaderState::ContentType = resp->ContentType;
        stream = resp->GetResponseStream();

        array<Byte>^ buf = gcnew array<Byte>(8 * 1024 * 1024);
        array<Byte>^ chunk = gcnew array<Byte>(32768);
        int len = 0;

        while (StreamReaderState::IsRunning && myGen == StreamReaderState::Generation) {
            int n = stream->Read(chunk, 0, chunk->Length);
            if (n <= 0) {
                if (StreamReaderState::IsRunning && myGen == StreamReaderState::Generation) {
                    StreamReaderState::LastError = L"Server closed the connection";
                }
                break;
            }
            StreamReaderState::TotalBytes += n;

            if (len + n > buf->Length) len = 0;      // safety: never overflow
            Buffer::BlockCopy(chunk, 0, buf, len, n);
            len += n;

            // Walk all complete JPEGs in the buffer, keep only the newest one
            int pos = 0, bestS = -1, bestE = -1, keepFrom = len;
            while (true) {
                int st = FindMarker(buf, pos, len, 0xD8);
                if (st < 0) {
                    keepFrom = (len > 0 && buf[len - 1] == 0xFF) ? len - 1 : len;
                    break;
                }
                int en = FindMarker(buf, st + 2, len, 0xD9);
                if (en < 0) { keepFrom = st; break; }  // frame still arriving
                bestS = st; bestE = en;
                pos = en + 2;
                keepFrom = pos;
            }

            if (bestS >= 0) {
                Bitmap^ decoded = DecodeJpegBytes(buf, bestS, bestE);
                if (decoded != nullptr && myGen == StreamReaderState::Generation) {
                    Monitor::Enter(StreamReaderState::SyncLock);
                    try {
                        if (StreamReaderState::LatestFrame != nullptr) {
                            delete StreamReaderState::LatestFrame;
                        }
                        StreamReaderState::LatestFrame = decoded;
                    }
                    finally {
                        Monitor::Exit(StreamReaderState::SyncLock);
                    }
                    StreamReaderState::FirstFrameEvent->Set();
                }
                else if (decoded != nullptr) {
                    delete decoded;
                }
            }

            if (keepFrom > 0) {
                int remaining = len - keepFrom;
                if (remaining > 0) Buffer::BlockCopy(buf, keepFrom, buf, 0, remaining);
                len = remaining;
            }
        }
    }
    catch (Exception^ ex) {
        if (StreamReaderState::IsRunning && myGen == StreamReaderState::Generation) {
            StreamReaderState::LastError = ex->Message;
        }
    }
    finally {
        try { if (stream != nullptr) stream->Close(); }
        catch (Exception^) {}
        try { if (resp != nullptr) resp->Close(); }
        catch (Exception^) {}
        if (myGen == StreamReaderState::Generation) {
            StreamReaderState::ActiveResp = nullptr;
            StreamReaderState::IsRunning = false;
            StreamReaderState::FirstFrameEvent->Set();
        }
    }
}

bool StartDroidCamStream(String^ url, String^% outError) {
    StopDroidCamStream();
    outError = L"";
    StreamReaderState::Generation = StreamReaderState::Generation + 1;
    StreamReaderState::LastError = L"";
    StreamReaderState::ContentType = L"";
    StreamReaderState::TotalBytes = 0;
    StreamReaderState::Url = url;
    StreamReaderState::IsRunning = true;
    StreamReaderState::FirstFrameEvent->Reset();

    StreamReaderState::WorkerThread = gcnew Thread(gcnew ThreadStart(&StreamWorkerLoop));
    StreamReaderState::WorkerThread->IsBackground = true;
    StreamReaderState::WorkerThread->Start();

    bool signaled = StreamReaderState::FirstFrameEvent->WaitOne(10000);
    bool hasFrame = false;
    Monitor::Enter(StreamReaderState::SyncLock);
    try {
        hasFrame = (StreamReaderState::LatestFrame != nullptr);
    }
    finally {
        Monitor::Exit(StreamReaderState::SyncLock);
    }

    if (!hasFrame) {
        String^ ct = StreamReaderState::ContentType;
        String^ ctShow = String::IsNullOrEmpty(ct) ? gcnew String(L"none") : ct;
        String^ info = String::Format(L" (received {0} bytes, Content-Type: {1})",
            StreamReaderState::TotalBytes, ctShow);
        if (!String::IsNullOrEmpty(ct) && ct->IndexOf(L"text/html", StringComparison::OrdinalIgnoreCase) >= 0) {
            info += L" - got a web page, check the IP/port/path";
        }

        if (!String::IsNullOrWhiteSpace(StreamReaderState::LastError)) {
            outError = StreamReaderState::LastError + info;
        }
        else if (!signaled) {
            outError = L"No video frame within 10 seconds" + info;
        }
        else {
            outError = L"Stream ended before the first frame" + info;
        }
        StopDroidCamStream();
        return false;
    }

    return true;
}

void StopDroidCamStream() {
    StreamReaderState::IsRunning = false;

    // Closing the response aborts a blocking Read, so the old connection is released
    // immediately (DroidCam only serves one client at a time).
    WebResponse^ r = StreamReaderState::ActiveResp;
    if (r != nullptr) {
        try { r->Close(); }
        catch (Exception^) {}
    }

    Thread^ t = StreamReaderState::WorkerThread;
    if (t != nullptr && t->IsAlive) {
        t->Join(2000);
    }
    StreamReaderState::WorkerThread = nullptr;

    Monitor::Enter(StreamReaderState::SyncLock);
    try {
        if (StreamReaderState::LatestFrame != nullptr) {
            delete StreamReaderState::LatestFrame;
            StreamReaderState::LatestFrame = nullptr;
        }
    }
    finally {
        Monitor::Exit(StreamReaderState::SyncLock);
    }
}

Bitmap^ GetLatestDroidCamFrame() {
    Monitor::Enter(StreamReaderState::SyncLock);
    try {
        Bitmap^ f = StreamReaderState::LatestFrame;
        StreamReaderState::LatestFrame = nullptr;   // caller now owns it (no copy)
        return f;
    }
    finally {
        Monitor::Exit(StreamReaderState::SyncLock);
    }
}

Bitmap^ FetchDroidCamFrame(String^ url, String^% outError) {
    if (!StreamReaderState::IsRunning) {
        if (!StartDroidCamStream(url, outError)) return nullptr;
    }
    return GetLatestDroidCamFrame();
}

static std::vector<float> g_chw;   // reused every frame (detector thread only)

DetectionSummary DetectCoinBoxes(
    Bitmap^ inputBmp,
    const std::wstring& modelPath,
    float confThreshold,
    std::vector<CoinBox>& outBoxes
) {
    DetectionSummary result;
    outBoxes.clear();
    if (inputBmp == nullptr) {
        result.message = "No input image available for detection.";
        return result;
    }

    g_intraThreads = std::max(2, std::min(6, Environment::ProcessorCount - 2));

    int inputW = 640;
    int inputH = 640;
    std::string err;
    if (!EnsureSession(modelPath, inputW, inputH, err)) {
        result.success = false;
        result.message = err;
        return result;
    }

    const int srcW = inputBmp->Width;
    const int srcH = inputBmp->Height;
    float scale = std::min(
        static_cast<float>(inputW) / static_cast<float>(srcW),
        static_cast<float>(inputH) / static_cast<float>(srcH)
    );
    int scaledW = std::max(1, static_cast<int>(std::round(srcW * scale)));
    int scaledH = std::max(1, static_cast<int>(std::round(srcH * scale)));
    int padX = (inputW - scaledW) / 2;
    int padY = (inputH - scaledH) / 2;

    Bitmap^ letterboxed = gcnew Bitmap(inputW, inputH, PixelFormat::Format24bppRgb);
    Graphics^ gLb = Graphics::FromImage(letterboxed);
    gLb->Clear(Color::FromArgb(114, 114, 114));
    gLb->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::Bilinear;
    gLb->PixelOffsetMode = System::Drawing::Drawing2D::PixelOffsetMode::Half;
    gLb->DrawImage(inputBmp, padX, padY, scaledW, scaledH);
    delete gLb;

    BitmapData^ data = letterboxed->LockBits(
        System::Drawing::Rectangle(0, 0, inputW, inputH),
        ImageLockMode::ReadOnly,
        PixelFormat::Format24bppRgb
    );

    const size_t planeSize = static_cast<size_t>(inputH) * inputW;
    g_chw.resize(planeSize * 3);
    float* pr = g_chw.data();
    float* pg = pr + planeSize;
    float* pb = pg + planeSize;
    const float k = 1.0f / 255.0f;
    unsigned char* basePtr = static_cast<unsigned char*>(data->Scan0.ToPointer());
    const int stride = data->Stride;

    for (int y = 0; y < inputH; ++y) {
        const unsigned char* row = basePtr + y * stride;
        const size_t o = static_cast<size_t>(y) * inputW;
        for (int x = 0; x < inputW; ++x) {
            pb[o + x] = row[x * 3 + 0] * k;
            pg[o + x] = row[x * 3 + 1] * k;
            pr[o + x] = row[x * 3 + 2] * k;
        }
    }
    letterboxed->UnlockBits(data);
    delete letterboxed;

    LetterboxInfo lbInfo;
    lbInfo.scale = scale;
    lbInfo.padX = static_cast<float>(padX);
    lbInfo.padY = static_cast<float>(padY);

    float useConf = std::max(confThreshold, kMinConf);

    NativeDetResult nativeRes = RunYoloOnnxNative(
        g_chw.data(), inputW, inputH, srcW, srcH, lbInfo, useConf
    );

    if (!nativeRes.success) {
        result.success = false;
        result.message = nativeRes.message;
        return result;
    }

    outBoxes = nativeRes.boxes;

    int c1 = 0, c5 = 0, c10 = 0;
    for (size_t i = 0; i < outBoxes.size(); ++i) {
        int d = outBoxes[i].mappedDenom;
        if (d == 1) c1++;
        else if (d == 5) c5++;
        else if (d == 10) c10++;
    }

    result.baht1 = c1;
    result.baht5 = c5;
    result.baht10 = c10;
    result.success = true;
    result.message = nativeRes.message;
    return result;
}

void DrawCoinBoxes(Bitmap^ bmp, const std::vector<CoinBox>& boxes) {
    if (bmp == nullptr || boxes.empty()) return;

    Graphics^ g = Graphics::FromImage(bmp);
    System::Drawing::Font^ font = gcnew System::Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);

    for (size_t i = 0; i < boxes.size(); ++i) {
        const CoinBox& b = boxes[i];

        String^ labelName = L"Coin";
        Color boxColor = Color::Gray;

        if (b.mappedDenom == 1) {
            labelName = L"1 Baht";
            boxColor = Color::FromArgb(22, 163, 74);
        }
        else if (b.mappedDenom == 5) {
            labelName = L"5 Baht";
            boxColor = Color::FromArgb(37, 99, 235);
        }
        else if (b.mappedDenom == 10) {
            labelName = L"10 Baht";
            boxColor = Color::FromArgb(217, 119, 6);
        }
        else if (b.mappedDenom == 2) {
            labelName = L"2 Baht (not counted)";
        }

        Pen^ pen = gcnew Pen(boxColor, 3.0f);
        SolidBrush^ brush = gcnew SolidBrush(boxColor);
        g->DrawRectangle(pen, b.x1, b.y1, std::max(1.0f, b.x2 - b.x1), std::max(1.0f, b.y2 - b.y1));

        int pct = static_cast<int>(b.score * 100.0f);
        String^ text = labelName + L" (" + pct.ToString() + L"%)";
        g->DrawString(text, font, brush, b.x1, std::max(4.0f, b.y1 - 24.0f));

        delete pen;
        delete brush;
    }

    delete font;
    delete g;
}

DetectionSummary DetectCoinsFromBitmap(
    Bitmap^ inputBmp,
    const std::wstring& modelPath,
    float confThreshold,
    Bitmap^% outAnnotatedBmp
) {
    std::vector<CoinBox> boxes;
    DetectionSummary result = DetectCoinBoxes(inputBmp, modelPath, confThreshold, boxes);
    if (!result.success) return result;

    Bitmap^ canvas = gcnew Bitmap(inputBmp->Width, inputBmp->Height, PixelFormat::Format24bppRgb);
    Graphics^ g = Graphics::FromImage(canvas);
    g->DrawImage(inputBmp, 0, 0, inputBmp->Width, inputBmp->Height);
    delete g;
    DrawCoinBoxes(canvas, boxes);
    outAnnotatedBmp = canvas;
    return result;
}