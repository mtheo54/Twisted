// Fenêtres d'ouverture et d'enregistrement sous Windows (boîtes de dialogue communes).
#include "Dialogs.h"

#include <windows.h>
#include <commdlg.h>

#include <string>

namespace skinstudio {

namespace {
std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.data(), n);
    return w;
}
std::string narrow(const wchar_t* w) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1) return {};
    std::string s((size_t)n - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr);
    return s;
}
} // namespace

std::string openFileDialog(void* window, Kind kind) {
    wchar_t buf[4096] = L"";
    // filtres : paires « libellé \0 motifs \0 », terminées par \0\0
    static const wchar_t kSkin[] = L"Skins RAW 2 (*.raw2skin, *.zip)\0*.raw2skin;*.zip\0Tous les fichiers\0*.*\0";
    static const wchar_t kMedia[] = L"Images et vidéos\0*.png;*.jpg;*.jpeg;*.gif;*.bmp;*.webp;*.tif;*.tiff;*.mp4;*.mov;*.m4v;*.avi;*.wmv\0Tous les fichiers\0*.*\0";
    OPENFILENAMEW of{};
    of.lStructSize = sizeof of;
    of.hwndOwner = (HWND)window;
    of.lpstrFilter = kind == Kind::Skin ? kSkin : kMedia;
    of.lpstrFile = buf;
    of.nMaxFile = (DWORD)(sizeof buf / sizeof buf[0]);
    of.lpstrTitle = kind == Kind::Skin ? L"Ouvrir un skin" : L"Choisir une image ou une vidéo de fond";
    of.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&of) ? narrow(buf) : std::string();
}

std::string saveFileDialog(void* window, const std::string& suggestedName) {
    wchar_t buf[4096] = L"";
    const std::wstring w = wide(suggestedName);
    wcsncpy(buf, w.c_str(), sizeof buf / sizeof buf[0] - 1);
    OPENFILENAMEW of{};
    of.lStructSize = sizeof of;
    of.hwndOwner = (HWND)window;
    of.lpstrFilter = L"Skin RAW 2 (*.raw2skin)\0*.raw2skin\0";
    of.lpstrDefExt = L"raw2skin";
    of.lpstrFile = buf;
    of.nMaxFile = (DWORD)(sizeof buf / sizeof buf[0]);
    of.lpstrTitle = L"Enregistrer le skin";
    of.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    return GetSaveFileNameW(&of) ? narrow(buf) : std::string();
}

} // namespace skinstudio
