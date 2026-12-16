#pragma once
#include "CoinTypes.h"
#include "CoinEngine.h"

namespace CoinCounterApp {

    using namespace System;
    using namespace System::ComponentModel;
    using namespace System::Collections;
    using namespace System::Windows::Forms;
    using namespace System::Data;
    using namespace System::Drawing;

    public ref class CameraForm : public System::Windows::Forms::Form {
    public:
        CameraForm(void);

    protected:
        ~CameraForm();

        // Make sure the camera/worker stops even when the user closes with the X button
        virtual void OnFormClosing(System::Windows::Forms::FormClosingEventArgs^ e) override {
            StopRealtimeCamera();
            System::Windows::Forms::Form::OnFormClosing(e);
        }

    private: System::Windows::Forms::PictureBox^ picLive;
    private: System::Windows::Forms::Label^ lblLiveStatus;
    private: System::Windows::Forms::Button^ btnStopAndReturn;
    private: System::Windows::Forms::Button^ btnSave;
    private: System::Windows::Forms::Timer^ timerRealtime;   // UI refresh only (no detection here)
    private: System::ComponentModel::Container^ components;

           // ---- realtime pipeline ----
           //  frame loop thread : newest camera frame -> draw latest boxes -> hand to UI   (runs at camera fps)
           //  detector thread   : takes a copy of a frame -> YOLO -> publishes boxes/counts (runs at AI speed)
           //  UI timer          : just shows the newest frame
    private: System::Threading::Thread^ worker;
    private: System::Threading::Thread^ detThread;
    private: System::Threading::AutoResetEvent^ detEvent;
    private: volatile bool running;

    private: Object^ frameLock;          // UI hand-off
    private: Bitmap^ pendingImage;
    private: String^ pendingStatus;
    private: bool pendingHasCounts;
    private: bool hasNewResult;
    private: int pBaht1;
    private: int pBaht5;
    private: int pBaht10;

    private: Object^ detLock;            // detector input slot + latest detection
    private: Bitmap^ detInput;
    private: std::vector<CoinBox>* detBoxes;
    private: bool detReady;
    private: String^ detStatus;
    private: int dBaht1;
    private: int dBaht5;
    private: int dBaht10;

    private: volatile int camFps;
    private: volatile int aiFps;
    private: DateTime lastExportTime;

#pragma region Windows Form Designer generated code
           void InitializeComponent(void) {
               this->components = (gcnew System::ComponentModel::Container());
               this->picLive = (gcnew System::Windows::Forms::PictureBox());
               this->lblLiveStatus = (gcnew System::Windows::Forms::Label());
               this->btnStopAndReturn = (gcnew System::Windows::Forms::Button());
               this->btnSave = (gcnew System::Windows::Forms::Button());
               this->timerRealtime = (gcnew System::Windows::Forms::Timer(this->components));
               (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picLive))->BeginInit();
               this->SuspendLayout();

               this->picLive->BackColor = System::Drawing::Color::Black;
               this->picLive->Location = System::Drawing::Point(16, 56);
               this->picLive->Name = L"picLive";
               this->picLive->Size = System::Drawing::Size(640, 420);
               this->picLive->SizeMode = System::Windows::Forms::PictureBoxSizeMode::Zoom;
               this->picLive->TabIndex = 0;
               this->picLive->TabStop = false;

               this->lblLiveStatus->AutoSize = true;
               this->lblLiveStatus->Location = System::Drawing::Point(16, 486);
               this->lblLiveStatus->Name = L"lblLiveStatus";
               this->lblLiveStatus->Size = System::Drawing::Size(220, 20);
               this->lblLiveStatus->TabIndex = 1;
               this->lblLiveStatus->Text = L"Realtime: Starting camera...";

               this->btnStopAndReturn->Location = System::Drawing::Point(466, 480);
               this->btnStopAndReturn->Name = L"btnStopAndReturn";
               this->btnStopAndReturn->Size = System::Drawing::Size(190, 34);
               this->btnStopAndReturn->TabIndex = 2;
               this->btnStopAndReturn->Text = L"Done";
               this->btnStopAndReturn->UseVisualStyleBackColor = true;
               this->btnStopAndReturn->Click += gcnew System::EventHandler(this, &CameraForm::btnStopAndReturn_Click);

               this->btnSave->Location = System::Drawing::Point(16, 12);
               this->btnSave->Name = L"btnSave";
               this->btnSave->Size = System::Drawing::Size(150, 34);
               this->btnSave->TabIndex = 3;
               this->btnSave->Text = L"Save As...";
               this->btnSave->UseVisualStyleBackColor = true;
               this->btnSave->Click += gcnew System::EventHandler(this, &CameraForm::btnSave_Click);

               this->timerRealtime->Interval = 10;
               this->timerRealtime->Tick += gcnew System::EventHandler(this, &CameraForm::timerRealtime_Tick);

               this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
               this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
               this->BackColor = System::Drawing::Color::FromArgb(244, 246, 248);
               this->ClientSize = System::Drawing::Size(672, 528);
               this->Controls->Add(this->btnSave);
               this->Controls->Add(this->btnStopAndReturn);
               this->Controls->Add(this->lblLiveStatus);
               this->Controls->Add(this->picLive);
               this->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F));
               this->Name = L"CameraForm";
               this->Text = L"Realtime Coin Scanner";
               (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picLive))->EndInit();
               this->ResumeLayout(false);
               this->PerformLayout();
           }
#pragma endregion

    private:
        void StartRealtimeCamera();
        void StopRealtimeCamera();

        void WorkerLoop();     // frame loop (camera fps)
        void DetectorLoop();   // AI thread
        void PublishResult(Bitmap^ img, bool hasCounts, int b1, int b5, int b10, String^ status);
        void PublishStatus(String^ status);

        System::Void timerRealtime_Tick(System::Object^ sender, System::EventArgs^ e);
        System::Void btnStopAndReturn_Click(System::Object^ sender, System::EventArgs^ e);
        System::Void btnSave_Click(System::Object^ sender, System::EventArgs^ e);
    };
}