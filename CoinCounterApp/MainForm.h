#pragma once
#include "CoinTypes.h"
#include "CameraForm.h"

namespace CoinCounterApp {

    using namespace System;
    using namespace System::ComponentModel;
    using namespace System::Collections;
    using namespace System::Windows::Forms;
    using namespace System::Data;
    using namespace System::Drawing;

    public ref class MainForm : public System::Windows::Forms::Form {
    public:
        MainForm(void) {
            CoinSessionData::LoadSettings();
            InitializeComponent();
            txtAddress->Text = CoinSessionData::DroidCamAddress;
            RefreshSummaryUI();
        }

    protected:
        ~MainForm() {
            if (components) {
                delete components;
            }
        }

    private: System::Windows::Forms::PictureBox^ picSummary;
    private: System::Windows::Forms::Button^ btnOpenCamera;
    private: System::Windows::Forms::Button^ btnReset;
    private: System::Windows::Forms::Button^ btnSaveAs;
    private: System::Windows::Forms::Button^ btnExit;
    private: System::Windows::Forms::Label^ lblAddress;
    private: System::Windows::Forms::TextBox^ txtAddress;
    private: System::Windows::Forms::Label^ lbl1Baht;
    private: System::Windows::Forms::Label^ lbl5Baht;
    private: System::Windows::Forms::Label^ lbl10Baht;
    private: System::Windows::Forms::Label^ lblTotalCoins;
    private: System::Windows::Forms::Label^ lblTotalMoney;
    private: System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
           void InitializeComponent(void) {
               this->picSummary = (gcnew System::Windows::Forms::PictureBox());
               this->btnOpenCamera = (gcnew System::Windows::Forms::Button());
               this->btnReset = (gcnew System::Windows::Forms::Button());
               this->btnSaveAs = (gcnew System::Windows::Forms::Button());
               this->btnExit = (gcnew System::Windows::Forms::Button());
               this->lblAddress = (gcnew System::Windows::Forms::Label());
               this->txtAddress = (gcnew System::Windows::Forms::TextBox());
               this->lbl1Baht = (gcnew System::Windows::Forms::Label());
               this->lbl5Baht = (gcnew System::Windows::Forms::Label());
               this->lbl10Baht = (gcnew System::Windows::Forms::Label());
               this->lblTotalCoins = (gcnew System::Windows::Forms::Label());
               this->lblTotalMoney = (gcnew System::Windows::Forms::Label());
               (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picSummary))->BeginInit();
               this->SuspendLayout();

               this->picSummary->BackColor = System::Drawing::Color::FromArgb(226, 232, 240);
               this->picSummary->Location = System::Drawing::Point(18, 58);
               this->picSummary->Name = L"picSummary";
               this->picSummary->Size = System::Drawing::Size(540, 400);
               this->picSummary->SizeMode = System::Windows::Forms::PictureBoxSizeMode::Zoom;
               this->picSummary->TabIndex = 0;
               this->picSummary->TabStop = false;

               this->btnOpenCamera->Location = System::Drawing::Point(18, 474);
               this->btnOpenCamera->Name = L"btnOpenCamera";
               this->btnOpenCamera->Size = System::Drawing::Size(270, 36);
               this->btnOpenCamera->TabIndex = 1;
               this->btnOpenCamera->Text = L"Start Realtime Detection";
               this->btnOpenCamera->UseVisualStyleBackColor = true;
               this->btnOpenCamera->Click += gcnew System::EventHandler(this, &MainForm::btnOpenCamera_Click);

               this->btnReset->Location = System::Drawing::Point(298, 474);
               this->btnReset->Name = L"btnReset";
               this->btnReset->Size = System::Drawing::Size(260, 36);
               this->btnReset->TabIndex = 2;
               this->btnReset->Text = L"Reset";
               this->btnReset->UseVisualStyleBackColor = true;
               this->btnReset->Click += gcnew System::EventHandler(this, &MainForm::btnReset_Click);

               this->lbl1Baht->AutoSize = true;
               this->lbl1Baht->Location = System::Drawing::Point(582, 28);
               this->lbl1Baht->Name = L"lbl1Baht";
               this->lbl1Baht->Size = System::Drawing::Size(120, 24);
               this->lbl1Baht->TabIndex = 4;
               this->lbl1Baht->Text = L"1 Baht Coins : 0";

               this->lbl5Baht->AutoSize = true;
               this->lbl5Baht->Location = System::Drawing::Point(582, 72);
               this->lbl5Baht->Name = L"lbl5Baht";
               this->lbl5Baht->Size = System::Drawing::Size(120, 24);
               this->lbl5Baht->TabIndex = 5;
               this->lbl5Baht->Text = L"5 Baht Coins : 0";

               this->lbl10Baht->AutoSize = true;
               this->lbl10Baht->Location = System::Drawing::Point(582, 116);
               this->lbl10Baht->Name = L"lbl10Baht";
               this->lbl10Baht->Size = System::Drawing::Size(130, 24);
               this->lbl10Baht->TabIndex = 6;
               this->lbl10Baht->Text = L"10 Baht Coins : 0";

               this->lblTotalCoins->AutoSize = true;
               this->lblTotalCoins->Font = (gcnew System::Drawing::Font(L"Segoe UI", 12, System::Drawing::FontStyle::Bold));
               this->lblTotalCoins->Location = System::Drawing::Point(582, 185);
               this->lblTotalCoins->Name = L"lblTotalCoins";
               this->lblTotalCoins->Size = System::Drawing::Size(160, 27);
               this->lblTotalCoins->TabIndex = 7;
               this->lblTotalCoins->Text = L"Total Coins : 0";

               this->lblTotalMoney->AutoSize = true;
               this->lblTotalMoney->Font = (gcnew System::Drawing::Font(L"Segoe UI", 14, System::Drawing::FontStyle::Bold));
               this->lblTotalMoney->ForeColor = System::Drawing::Color::FromArgb(15, 118, 110);
               this->lblTotalMoney->Location = System::Drawing::Point(582, 235);
               this->lblTotalMoney->Name = L"lblTotalMoney";
               this->lblTotalMoney->Size = System::Drawing::Size(160, 32);
               this->lblTotalMoney->TabIndex = 8;
               this->lblTotalMoney->Text = L"Total Amount : 0 THB";

               this->lblAddress->AutoSize = true;
               this->lblAddress->Location = System::Drawing::Point(582, 305);
               this->lblAddress->Name = L"lblAddress";
               this->lblAddress->Size = System::Drawing::Size(150, 24);
               this->lblAddress->TabIndex = 9;
               this->lblAddress->Text = L"DroidCam IP : Port";

               this->txtAddress->Location = System::Drawing::Point(582, 335);
               this->txtAddress->Name = L"txtAddress";
               this->txtAddress->Size = System::Drawing::Size(250, 31);
               this->txtAddress->TabIndex = 10;

               this->btnSaveAs->Location = System::Drawing::Point(18, 12);
               this->btnSaveAs->Name = L"btnSaveAs";
               this->btnSaveAs->Size = System::Drawing::Size(150, 34);
               this->btnSaveAs->TabIndex = 11;
               this->btnSaveAs->Text = L"Save As...";
               this->btnSaveAs->UseVisualStyleBackColor = true;
               this->btnSaveAs->Click += gcnew System::EventHandler(this, &MainForm::btnSaveAs_Click);

               this->btnExit->Location = System::Drawing::Point(582, 474);
               this->btnExit->Name = L"btnExit";
               this->btnExit->Size = System::Drawing::Size(260, 36);
               this->btnExit->TabIndex = 12;
               this->btnExit->Text = L"Exit";
               this->btnExit->UseVisualStyleBackColor = true;
               this->btnExit->Click += gcnew System::EventHandler(this, &MainForm::btnExit_Click);

               this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
               this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
               this->BackColor = System::Drawing::Color::FromArgb(244, 246, 248);
               this->ClientSize = System::Drawing::Size(860, 530);
               this->Controls->Add(this->lblTotalMoney);
               this->Controls->Add(this->lblTotalCoins);
               this->Controls->Add(this->lbl10Baht);
               this->Controls->Add(this->lbl5Baht);
               this->Controls->Add(this->lbl1Baht);
               this->Controls->Add(this->btnExit);
               this->Controls->Add(this->btnSaveAs);
               this->Controls->Add(this->txtAddress);
               this->Controls->Add(this->lblAddress);
               this->Controls->Add(this->btnReset);
               this->Controls->Add(this->btnOpenCamera);
               this->Controls->Add(this->picSummary);
               this->Font = (gcnew System::Drawing::Font(L"Segoe UI", 11));
               this->Name = L"MainForm";
               this->Text = L"Thai Coin Counter (1, 5, 10 Baht)";
               (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picSummary))->EndInit();
               this->ResumeLayout(false);
               this->PerformLayout();
           }
#pragma endregion

    private:
        void RefreshSummaryUI() {
            lbl1Baht->Text = L"1 Baht Coins : " + CoinSessionData::Count1Baht.ToString();
            lbl5Baht->Text = L"5 Baht Coins : " + CoinSessionData::Count5Baht.ToString();
            lbl10Baht->Text = L"10 Baht Coins : " + CoinSessionData::Count10Baht.ToString();
            lblTotalCoins->Text = L"Total Coins : " + CoinSessionData::GetTotalCoins().ToString();
            lblTotalMoney->Text = L"Total Amount : " + CoinSessionData::GetTotalMoney().ToString() + L" THB";
            if (CoinSessionData::DetectedImage != nullptr) {
                picSummary->Image = CoinSessionData::DetectedImage;
            }
        }

    private: System::Void btnOpenCamera_Click(System::Object^ sender, System::EventArgs^ e) {
        CoinSessionData::DroidCamAddress = txtAddress->Text->Trim();
        CoinSessionData::SaveSettings();
        CoinSessionData::DroidCamUrl = CoinSessionData::BuildUrl(CoinSessionData::DroidCamAddress);

        CameraForm^ f = gcnew CameraForm();
        f->ShowDialog();
        RefreshSummaryUI();
    }

    private: System::Void btnSaveAs_Click(System::Object^ sender, System::EventArgs^ e) {
        if (CoinSessionData::DetectedImage == nullptr) {
            MessageBox::Show(L"No detected image yet. Run realtime detection first.", L"Save As");
            return;
        }
        CoinSessionData::SaveImageAs(CoinSessionData::DetectedImage);
    }

    private: System::Void btnExit_Click(System::Object^ sender, System::EventArgs^ e) {
        this->Close();
    }

    private: System::Void btnReset_Click(System::Object^ sender, System::EventArgs^ e) {
        CoinSessionData::Reset();
        picSummary->Image = nullptr;
        RefreshSummaryUI();
    }
    };
}