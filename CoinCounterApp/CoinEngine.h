#pragma once
#include <string>
#include <vector>

struct DetectionSummary {
    int baht1 = 0;
    int baht5 = 0;
    int baht10 = 0;
    bool success = false;
    std::string message = "";
};

// One detected coin (coordinates are in the original image's pixels)
struct CoinBox {
    float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
    float score = 0.0f;
    int rawClassId = 0;
    int mappedDenom = 0;   // 1, 2, 5 or 10
    float diameter = 0.0f;
};

bool StartDroidCamStream(System::String^ url, System::String^% outError);
void StopDroidCamStream();
// Returns the newest decoded frame (caller owns/disposes it) or nullptr if no new frame yet.
System::Drawing::Bitmap^ GetLatestDroidCamFrame();

System::Drawing::Bitmap^ FetchDroidCamFrame(System::String^ url, System::String^% outError);

// Inference only (no drawing) - used by the realtime pipeline
DetectionSummary DetectCoinBoxes(
    System::Drawing::Bitmap^ inputBmp,
    const std::wstring& modelPath,
    float confThreshold,
    std::vector<CoinBox>& outBoxes
);

// Draws boxes + labels directly onto bmp
void DrawCoinBoxes(System::Drawing::Bitmap^ bmp, const std::vector<CoinBox>& boxes);

// Old API: detect + return an annotated copy
DetectionSummary DetectCoinsFromBitmap(
    System::Drawing::Bitmap^ inputBmp,
    const std::wstring& modelPath,
    float confThreshold,
    System::Drawing::Bitmap^% outAnnotatedBmp
);