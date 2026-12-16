#pragma once

public ref class CoinSessionData {
public:
    static int Count1Baht = 0;
    static int Count5Baht = 0;
    static int Count10Baht = 0;
    // What the user types in MainForm (IP, IP:port, or a full URL). Saved to droidcam.txt
    static System::String^ DroidCamAddress = L"172.30.91.64:4747";
    // Full stream URL actually used by CameraForm (built from DroidCamAddress)
    static System::String^ DroidCamUrl = L"http://172.30.91.64:4747/video";

    // "172.30.91.64" -> http://172.30.91.64:4747/video ; "ip:port" and full URLs also work
    static System::String^ BuildUrl(System::String^ input) {
        System::String^ a = (input == nullptr) ? L"" : input->Trim();
        if (a->Length == 0) return L"";
        if (!a->StartsWith(L"http://", System::StringComparison::OrdinalIgnoreCase) &&
            !a->StartsWith(L"https://", System::StringComparison::OrdinalIgnoreCase)) {
            a = L"http://" + a;
        }
        int schemeEnd = a->IndexOf(L"://", System::StringComparison::Ordinal) + 3;
        int slash = a->IndexOf(L'/', schemeEnd);
        System::String^ hostPort = (slash < 0) ? a->Substring(schemeEnd) : a->Substring(schemeEnd, slash - schemeEnd);
        System::String^ path = (slash < 0) ? L"/video" : a->Substring(slash);
        if (path == L"/") path = L"/video";
        if (!hostPort->Contains(L":")) hostPort = hostPort + L":4747";
        return a->Substring(0, schemeEnd) + hostPort + path;
    }

    static System::String^ SettingsPath() {
        return System::IO::Path::Combine(
            System::Windows::Forms::Application::StartupPath, L"droidcam.txt");
    }

    static void LoadSettings() {
        try {
            System::String^ p = SettingsPath();
            if (System::IO::File::Exists(p)) {
                System::String^ t = System::IO::File::ReadAllText(p)->Trim();
                if (t->Length > 0) DroidCamAddress = t;
            }
        }
        catch (System::Exception^) {}
    }

    static void SaveSettings() {
        try {
            System::IO::File::WriteAllText(SettingsPath(), DroidCamAddress);
        }
        catch (System::Exception^) {}
    }
    static System::Drawing::Bitmap^ CapturedImage = nullptr;
    static System::Drawing::Bitmap^ DetectedImage = nullptr;
    static System::String^ ExportedImagePath = nullptr;

    static int GetTotalCoins() {
        return Count1Baht + Count5Baht + Count10Baht;
    }

    static int GetTotalMoney() {
        return (Count1Baht * 1) + (Count5Baht * 5) + (Count10Baht * 10);
    }

    static System::String^ SaveExportedImage(System::Drawing::Bitmap^ img) {
        if (img == nullptr) return nullptr;
        System::String^ outDir = System::IO::Path::Combine(
            System::Windows::Forms::Application::StartupPath, L"ExportedCoins");
        System::IO::Directory::CreateDirectory(outDir);
        System::String^ fileName = L"coin_" +
            System::DateTime::Now.ToString(L"yyyyMMdd_HHmmss_fff") + L".jpg";
        System::String^ fullPath = System::IO::Path::Combine(outDir, fileName);
        img->Save(fullPath, System::Drawing::Imaging::ImageFormat::Jpeg);
        ExportedImagePath = fullPath;
        return fullPath;
    }

    // "Save As..." dialog (JPG / PNG). Returns true when a file was written.
    static bool SaveImageAs(System::Drawing::Bitmap^ img) {
        if (img == nullptr) return false;
        System::Windows::Forms::SaveFileDialog^ dlg = gcnew System::Windows::Forms::SaveFileDialog();
        dlg->Filter = L"JPEG image (*.jpg)|*.jpg|PNG image (*.png)|*.png";
        dlg->FileName = L"coin_" + System::DateTime::Now.ToString(L"yyyyMMdd_HHmmss");
        dlg->Title = L"Save detected image";
        bool saved = false;
        if (dlg->ShowDialog() == System::Windows::Forms::DialogResult::OK) {
            try {
                System::Drawing::Imaging::ImageFormat^ fmt = (dlg->FilterIndex == 2)
                    ? System::Drawing::Imaging::ImageFormat::Png
                    : System::Drawing::Imaging::ImageFormat::Jpeg;
                img->Save(dlg->FileName, fmt);
                saved = true;
            }
            catch (System::Exception^ ex) {
                System::Windows::Forms::MessageBox::Show(ex->Message, L"Save failed");
            }
        }
        delete dlg;
        return saved;
    }

    static void Reset() {
        Count1Baht = 0;
        Count5Baht = 0;
        Count10Baht = 0;
        CapturedImage = nullptr;
        DetectedImage = nullptr;
        ExportedImagePath = nullptr;
    }
};