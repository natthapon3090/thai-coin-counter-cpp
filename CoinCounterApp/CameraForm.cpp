#include <string>
#include <vector>
#include "CameraForm.h"

using namespace System;
using namespace System::Drawing;

namespace CoinCounterApp {

    CameraForm::CameraForm(void) {
        frameLock = gcnew Object();
        detLock = gcnew Object();
        detEvent = gcnew System::Threading::AutoResetEvent(false);
        detBoxes = new std::vector<CoinBox>();
        worker = nullptr;
        detThread = nullptr;
        running = false;
        pendingImage = nullptr;
        pendingStatus = nullptr;
        pendingHasCounts = false;
        hasNewResult = false;
        pBaht1 = pBaht5 = pBaht10 = 0;
        detInput = nullptr;
        detReady = false;
        detStatus = L"Loading model...";
        dBaht1 = dBaht5 = dBaht10 = 0;
        camFps = 0;
        aiFps = 0;
        lastExportTime = DateTime::MinValue;

        InitializeComponent();
        this->DoubleBuffered = true;
        StartRealtimeCamera();
    }

    CameraForm::~CameraForm() {
        StopRealtimeCamera();
        if (components) {
            delete components;
        }
    }

    // ------------------------------------------------------------------
    // Start / stop
    // ------------------------------------------------------------------
    void CameraForm::StartRealtimeCamera() {
        running = true;

        worker = gcnew System::Threading::Thread(
            gcnew System::Threading::ThreadStart(this, &CameraForm::WorkerLoop));
        worker->IsBackground = true;
        worker->Priority = System::Threading::ThreadPriority::AboveNormal;
        worker->Start();

        detThread = gcnew System::Threading::Thread(
            gcnew System::Threading::ThreadStart(this, &CameraForm::DetectorLoop));
        detThread->IsBackground = true;
        detThread->Start();

        timerRealtime->Start();
    }

    void CameraForm::StopRealtimeCamera() {
        if (timerRealtime != nullptr) {
            timerRealtime->Stop();
        }
        running = false;
        if (detEvent != nullptr) {
            detEvent->Set();   // wake the detector so it can exit
        }

        bool allDead = true;
        if (worker != nullptr) {
            if (worker->IsAlive && !worker->Join(3000)) allDead = false;
            worker = nullptr;
        }
        if (detThread != nullptr) {
            if (detThread->IsAlive && !detThread->Join(3000)) allDead = false;
            detThread = nullptr;
        }

        System::Threading::Monitor::Enter(frameLock);
        try {
            if (pendingImage != nullptr) {
                delete pendingImage;
                pendingImage = nullptr;
            }
        }
        finally {
            System::Threading::Monitor::Exit(frameLock);
        }

        System::Threading::Monitor::Enter(detLock);
        try {
            if (detInput != nullptr) {
                delete detInput;
                detInput = nullptr;
            }
            if (allDead && detBoxes != nullptr) {   // never free while a thread may still use it
                delete detBoxes;
                detBoxes = nullptr;
            }
        }
        finally {
            System::Threading::Monitor::Exit(detLock);
        }
    }

    // ------------------------------------------------------------------
    // Hand-off to the UI thread
    // ------------------------------------------------------------------
    void CameraForm::PublishResult(Bitmap^ img, bool hasCounts, int b1, int b5, int b10, String^ status) {
        System::Threading::Monitor::Enter(frameLock);
        try {
            if (img != nullptr) {
                if (pendingImage != nullptr) {
                    delete pendingImage;   // UI hasn't shown the previous one yet -> drop it
                }
                pendingImage = img;
            }
            pendingHasCounts = hasCounts;
            pBaht1 = b1;
            pBaht5 = b5;
            pBaht10 = b10;
            pendingStatus = status;
            hasNewResult = true;
        }
        finally {
            System::Threading::Monitor::Exit(frameLock);
        }
    }

    void CameraForm::PublishStatus(String^ status) {
        PublishResult(nullptr, false, 0, 0, 0, status);
    }

    // ------------------------------------------------------------------
    // Frame loop: runs as fast as the camera delivers (target 30+ fps).
    // It never waits for the AI: it just draws the most recent boxes.
    // ------------------------------------------------------------------
    void CameraForm::WorkerLoop() {
        bool droidMode = false;

        try {
            String^ err = L"";
            if (String::IsNullOrWhiteSpace(CoinSessionData::DroidCamUrl)) {
                err = L"DroidCam IP is empty (enter it on the main screen)";
            }
            else {
                PublishStatus(L"Connecting to DroidCam...");
                droidMode = StartDroidCamStream(CoinSessionData::DroidCamUrl, err);
            }

            bool ready = droidMode;
            if (!ready) {
                PublishStatus(L"DroidCam connect failed: " + err);
            }

            int idleMs = 0;
            int fpsCnt = 0;
            DateTime fpsStart = DateTime::Now;
            std::vector<CoinBox> localBoxes;

            while (running && ready) {
                try {
                    Bitmap^ frame = GetLatestDroidCamFrame();   // newest frame only
                    if (frame == nullptr) {
                        System::Threading::Thread::Sleep(2);
                        idleMs += 2;
                        if (idleMs > 3000) {                    // stream stalled -> reconnect
                            PublishStatus(L"Stream lost, reconnecting...");
                            StopDroidCamStream();
                            String^ err2 = L"";
                            StartDroidCamStream(CoinSessionData::DroidCamUrl, err2);
                            idleMs = 0;
                        }
                        continue;
                    }
                    idleMs = 0;

                    bool offered = false;
                    bool ok = false;
                    int c1 = 0, c5 = 0, c10 = 0;
                    String^ st = nullptr;

                    System::Threading::Monitor::Enter(detLock);
                    try {
                        if (detInput == nullptr) {              // detector is idle -> give it this frame
                            detInput = gcnew Bitmap(frame);
                            offered = true;
                        }
                        if (detBoxes != nullptr) {
                            localBoxes = *detBoxes;
                        }
                        ok = detReady;
                        c1 = dBaht1; c5 = dBaht5; c10 = dBaht10;
                        st = detStatus;
                    }
                    finally {
                        System::Threading::Monitor::Exit(detLock);
                    }
                    if (offered) detEvent->Set();

                    if (ok && localBoxes.size() > 0) {
                        DrawCoinBoxes(frame, localBoxes);
                    }

                    fpsCnt++;
                    if ((DateTime::Now - fpsStart).TotalMilliseconds >= 1000) {
                        camFps = fpsCnt;
                        fpsCnt = 0;
                        fpsStart = DateTime::Now;
                    }

                    PublishResult(frame, ok, c1, c5, c10, st);
                }
                catch (Exception^ ex) {
                    PublishStatus(L"Error: " + ex->Message);
                    System::Threading::Thread::Sleep(100);
                }
            }
        }
        catch (Exception^ ex) {
            PublishStatus(L"Error: " + ex->Message);
        }
        finally {
            if (droidMode) {
                StopDroidCamStream();
            }
        }
    }

    // ------------------------------------------------------------------
    // AI thread: always works on the newest frame handed over by the frame loop
    // ------------------------------------------------------------------
    void CameraForm::DetectorLoop() {
        std::vector<CoinBox> boxes;
        int cnt = 0;
        DateTime fpsStart = DateTime::Now;

        while (running) {
            if (!detEvent->WaitOne(100)) continue;
            if (!running) break;

            Bitmap^ input = nullptr;
            System::Threading::Monitor::Enter(detLock);
            try {
                input = detInput;
                detInput = nullptr;
            }
            finally {
                System::Threading::Monitor::Exit(detLock);
            }
            if (input == nullptr) continue;

            try {
                DetectionSummary res = DetectCoinBoxes(input, L"best.onnx", 0.45f, boxes);

                System::Threading::Monitor::Enter(detLock);
                try {
                    if (res.success && detBoxes != nullptr) {
                        *detBoxes = boxes;
                        dBaht1 = res.baht1;
                        dBaht5 = res.baht5;
                        dBaht10 = res.baht10;
                        detReady = true;
                        detStatus = nullptr;
                    }
                    else if (!res.success) {
                        detReady = false;
                        detStatus = gcnew String(res.message.c_str());
                    }
                }
                finally {
                    System::Threading::Monitor::Exit(detLock);
                }

                if (res.success) {
                    cnt++;
                    if ((DateTime::Now - fpsStart).TotalMilliseconds >= 1000) {
                        aiFps = cnt;
                        cnt = 0;
                        fpsStart = DateTime::Now;
                    }

                    // save a snapshot now and then (done here so the video never stalls)
                    int total = res.baht1 + res.baht5 + res.baht10;
                    if (total > 0 && (DateTime::Now - lastExportTime).TotalMilliseconds >= 1500) {
                        DrawCoinBoxes(input, boxes);
                        CoinSessionData::SaveExportedImage(input);
                        lastExportTime = DateTime::Now;
                    }
                }
            }
            catch (Exception^ ex) {
                System::Threading::Monitor::Enter(detLock);
                try {
                    detReady = false;
                    detStatus = L"Detect error: " + ex->Message;
                }
                finally {
                    System::Threading::Monitor::Exit(detLock);
                }
                System::Threading::Thread::Sleep(200);
            }
            finally {
                delete input;
            }
        }
    }

    // ------------------------------------------------------------------
    // UI thread: only shows the newest frame (very cheap)
    // ------------------------------------------------------------------
    System::Void CameraForm::timerRealtime_Tick(System::Object^ sender, System::EventArgs^ e) {
        Bitmap^ img = nullptr;
        String^ status = nullptr;
        bool hasCounts = false;
        bool fresh = false;
        int b1 = 0, b5 = 0, b10 = 0;

        System::Threading::Monitor::Enter(frameLock);
        try {
            if (hasNewResult) {
                fresh = true;
                img = pendingImage;
                pendingImage = nullptr;
                status = pendingStatus;
                hasCounts = pendingHasCounts;
                b1 = pBaht1;
                b5 = pBaht5;
                b10 = pBaht10;
                hasNewResult = false;
            }
        }
        finally {
            System::Threading::Monitor::Exit(frameLock);
        }

        if (!fresh) return;

        if (img != nullptr) {
            System::Drawing::Image^ old = picLive->Image;
            picLive->Image = img;

            if (hasCounts) {
                CoinSessionData::DetectedImage = img;
            }
            // free the previous frame unless MainForm still holds it as the summary image
            if (old != nullptr && !Object::ReferenceEquals(old, CoinSessionData::DetectedImage)) {
                delete old;
            }
        }

        String^ text = nullptr;
        if (hasCounts) {
            CoinSessionData::Count1Baht = b1;
            CoinSessionData::Count5Baht = b5;
            CoinSessionData::Count10Baht = b10;

            text = String::Format(
                L"1B:{0} 5B:{1} 10B:{2} | Total:{3} THB | Cam {4} FPS | AI {5} FPS",
                b1, b5, b10, CoinSessionData::GetTotalMoney(), camFps, aiFps
            );
        }
        else if (status != nullptr) {
            text = status;
        }

        if (text != nullptr && !String::Equals(lblLiveStatus->Text, text)) {
            lblLiveStatus->Text = text;
        }
    }

    System::Void CameraForm::btnSave_Click(System::Object^ sender, System::EventArgs^ e) {
        if (picLive->Image == nullptr) {
            MessageBox::Show(L"No image yet.", L"Save As");
            return;
        }
        // Copy first: the live frame keeps being replaced while the dialog is open
        Bitmap^ snap = gcnew Bitmap(picLive->Image);
        try {
            CoinSessionData::SaveImageAs(snap);
        }
        finally {
            delete snap;
        }
    }

    System::Void CameraForm::btnStopAndReturn_Click(System::Object^ sender, System::EventArgs^ e) {
        StopRealtimeCamera();
        this->Close();
    }
}