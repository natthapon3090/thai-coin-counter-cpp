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

    public ref class DetectorForm : public System::Windows::Forms::Form {
    public:
        DetectorForm(void) {
            InitializeComponent();
        }

    protected:
        ~DetectorForm() {
            if (components) {
                delete components;
            }
        }

    private: System::Windows::Forms::PictureBox^ picResult;
    private: System::Windows::Forms::Button^ btnRunDetect;
    private: System::Windows::Forms::Button^ btnConfirm;
    private: System::Windows::Forms::Label^ lblDetectStatus;
    private: System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
           void InitializeComponent(void) {
               this->picResult = (gcnew System::Windows::Forms::PictureBox());
               this->btnRunDetect = (gcnew System::Windows::Forms::Button());
               this->btnConfirm = (gcnew System::Windows::Forms::Button());
               this->lblDetectStatus = (gcnew System::Windows::Forms::Label());
               (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picResult))->BeginInit();
               this->SuspendLayout();

               this->picResult->BackColor = System::Drawing::Color::FromArgb(226, 232, 240);
               this->picResult->Location = System::Drawing::Point(16, 16);
               this->picResult->Name = L"picResult";
               this->picResult->Size = System::Drawing::Size(640, 400);
               this->picResult->SizeMode = System::Windows::Forms::PictureBoxSizeMode::Zoom;
               this->picResult->TabIndex = 0;
               this->picResult->TabStop = false;

               this->lblDetectStatus->AutoSize = true;
               this->lblDetectStatus->Location = System::Drawing::Point(16, 428);
               this->lblDetectStatus->Name = L"lblDetectStatus";
               this->lblDetectStatus->Size = System::Drawing::Size(160, 20);
               this->lblDetectStatus->TabIndex = 1;
               this->lblDetectStatus->Text = L"Status: Ready to detect coins";

               this->btnRunDetect->Location = System::Drawing::Point(16, 458);
               this->btnRunDetect->Name = L"btnRunDetect";
               this->btnRunDetect->Size = System::Drawing::Size(190, 34);
               this->btnRunDetect->TabIndex = 2;
               this->btnRunDetect->Text = L"Run Coin Detection";
               this->btnRunDetect->UseVisualStyleBackColor = true;
               this->btnRunDetect->Click += gcnew System::EventHandler(this, &DetectorForm::btnRunDetect_Click);

               this->btnConfirm->Location = System::Drawing::Point(466, 458);
               this->btnConfirm->Name = L"btnConfirm";
               this->btnConfirm->Size = System::Drawing::Size(190, 34);
               this->btnConfirm->TabIndex = 3;
               this->btnConfirm->Text = L"Confirm to Main";
               this->btnConfirm->UseVisualStyleBackColor = true;
               this->btnConfirm->Click += gcnew System::EventHandler(this, &DetectorForm::btnConfirm_Click);

               this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
               this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
               this->BackColor = System::Drawing::Color::FromArgb(244, 246, 248);
               this->ClientSize = System::Drawing::Size(674, 508);
               this->Controls->Add(this->btnConfirm);
               this->Controls->Add(this->btnRunDetect);
               this->Controls->Add(this->lblDetectStatus);
               this->Controls->Add(this->picResult);
               this->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F));
               this->Name = L"DetectorForm";
               this->Text = L"Coin Detector (DetectorForm)";
               this->Load += gcnew System::EventHandler(this, &DetectorForm::DetectorForm_Load);
               (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picResult))->EndInit();
               this->ResumeLayout(false);
               this->PerformLayout();
           }
#pragma endregion

    private: System::Void DetectorForm_Load(System::Object^ sender, System::EventArgs^ e) {
        if (CoinSessionData::CapturedImage != nullptr) {
            picResult->Image = CoinSessionData::CapturedImage;
        }
    }

    private: System::Void btnRunDetect_Click(System::Object^ sender, System::EventArgs^ e) {
        if (CoinSessionData::CapturedImage == nullptr) {
            MessageBox::Show(L"No captured image found. Please capture from DroidCam first.");
            return;
        }

        Bitmap^ annotated = nullptr;
        DetectionSummary res = DetectCoinsFromBitmap(
            CoinSessionData::CapturedImage,
            L"best.onnx",
            0.45f,
            annotated
        );

        if (!res.success) {
            MessageBox::Show(gcnew String(res.message.c_str()), L"Detection Notice");
            return;
        }

        CoinSessionData::Count1Baht = res.baht1;
        CoinSessionData::Count5Baht = res.baht5;
        CoinSessionData::Count10Baht = res.baht10;
        CoinSessionData::DetectedImage = annotated;
        picResult->Image = annotated;

        lblDetectStatus->Text = String::Format(
            L"Detected: 1 Baht = {0} | 5 Baht = {1} | 10 Baht = {2}",
            res.baht1, res.baht5, res.baht10
        );
    }

    private: System::Void btnConfirm_Click(System::Object^ sender, System::EventArgs^ e) {
        this->Close();
    }
    };
}