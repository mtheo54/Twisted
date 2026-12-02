// ABRASION Skin Studio, application de bureau (Windows, macOS).
//
// Le studio (tools/skin-studio/ABRASION-Skin-Studio.html, embarqué dans l'exécutable) est affiché dans
// une fenêtre native par le moteur web du système (WebView2 sous Windows, WebKit sous macOS) via la
// bibliothèque webview. L'application ajoute au studio :
//   raw2Install(nom, base64)  installe le skin directement dans Documents/Raw 2/Skins (RAW 2 le voit)
//   raw2SaveAs(nom, base64)   enregistre le .raw2skin où l'on veut (fenêtre du système)
//   raw2Open(type)            ouvre un skin ou une image / vidéo de fond (fenêtre du système)
//   raw2ShowSkins()           ouvre le dossier des skins de RAW 2
#include "Dialogs.h"
#include "core/Files.h"
#include "core/Json.h"
#include "core/Skin.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

#include "webview.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace raw2::embedded {
struct File {
    const char* name;
    const unsigned char* data;
    size_t size;
};
extern const File kFiles[];
} // namespace raw2::embedded

namespace {

using namespace raw2;

// --- base64 ---------------------------------------------------------------------------------
const char kB64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string b64encode(const std::vector<unsigned char>& d) {
    std::string o;
    o.reserve((d.size() + 2) / 3 * 4);
    size_t i = 0;
    for (; i + 2 < d.size(); i += 3) {
        const unsigned v = (unsigned)d[i] << 16 | (unsigned)d[i + 1] << 8 | d[i + 2];
        o += kB64[v >> 18 & 63]; o += kB64[v >> 12 & 63]; o += kB64[v >> 6 & 63]; o += kB64[v & 63];
    }
    if (i < d.size()) {
        const unsigned v = (unsigned)d[i] << 16 | (i + 1 < d.size() ? (unsigned)d[i + 1] << 8 : 0u);
        o += kB64[v >> 18 & 63]; o += kB64[v >> 12 & 63];
        o += i + 1 < d.size() ? kB64[v >> 6 & 63] : '=';
        o += '=';
    }
    return o;
}

bool b64decode(const std::string& s, std::vector<unsigned char>& out) {
    static int map[256];
    static bool init = false;
    if (!init) {
        for (int& m : map) m = -1;
        for (int k = 0; k < 64; ++k) map[(unsigned char)kB64[k]] = k;
        init = true;
    }
    out.clear();
    out.reserve(s.size() / 4 * 3);
    unsigned acc = 0;
    int bits = 0;
    for (const char ch : s) {
        if (ch == '=' || ch == '\n' || ch == '\r' || ch == ' ') continue;
        const int v = map[(unsigned char)ch];
        if (v < 0) return false;
        acc = acc << 6 | (unsigned)v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back((unsigned char)(acc >> bits & 0xFF));
        }
    }
    return true;
}

// réponse JSON d'une fonction liée
std::string reply(bool ok, const std::string& msg, const std::string& extraKey = {}, const std::string& extraVal = {}) {
    json::Value v = json::Value::object();
    v.set("ok", ok);
    v.set("message", msg);
    if (!extraKey.empty()) v.set(extraKey, extraVal);
    return v.dump();
}

std::string safeName(const std::string& raw) {
    std::string n;
    for (char ch : raw)
        if (!std::strchr("<>:\"/\\|?*", ch) && (unsigned char)ch >= 0x20) n += ch;
    return n.empty() ? std::string("skin") : n;
}

// dossier où l'application dépose la page du studio
std::string appDataDir() {
#ifdef _WIN32
    const char* la = std::getenv("LOCALAPPDATA");
    std::string base = la ? la : files::documentsDir();
#else
    const char* home = std::getenv("HOME");
    std::string base = std::string(home ? home : "/tmp") + "/Library/Application Support";
#endif
    return files::join(files::join(base, "ABRASION"), "Skin Studio");
}

std::string fileUrl(const std::string& path) {
    std::string p = path, o = "file:///";
    for (char& ch : p)
        if (ch == '\\') ch = '/';
    if (!p.empty() && p[0] == '/') p.erase(0, 1);
    static const char* hex = "0123456789ABCDEF";
    for (unsigned char ch : p) {
        if (std::isalnum(ch) || std::strchr("/-_.~:", ch)) o += (char)ch;
        else { o += '%'; o += hex[ch >> 4]; o += hex[ch & 15]; }
    }
    return o;
}

const raw2::embedded::File* studioPage() {
    for (const auto* f = raw2::embedded::kFiles; f->name; ++f)
        if (std::string(f->name).find(".html") != std::string::npos) return f;
    return nullptr;
}

int run() {
    const auto* page = studioPage();
    if (!page) return 1;
    const std::string dir = appDataDir();
    files::makeDirs(dir);
    const std::string htmlPath = files::join(dir, "studio.html");
    files::write(htmlPath, std::vector<unsigned char>(page->data, page->data + page->size));

    try {
        webview::webview w(false, nullptr);
        w.set_title("ABRASION Skin Studio");
        w.set_size(1440, 920, WEBVIEW_HINT_NONE);
        w.set_size(980, 680, WEBVIEW_HINT_MIN);
        void* win = w.window().ok() ? w.window().value() : nullptr;

        // installe le skin dans Documents/Raw 2/Skins (remplace un skin du même nom)
        w.bind("raw2Install", [](const std::string& req) -> std::string {
            json::Value a;
            if (!json::Value::parse(req, a) || a.size() < 2) return reply(false, "requ\xC3\xAAte invalide");
            std::vector<unsigned char> data;
            if (!b64decode(a[(size_t)1].str(), data)) return reply(false, "donn\xC3\xA9" "es invalides");
            const std::string tmp = files::join(appDataDir(), safeName(a[(size_t)0].str()) + ".raw2skin");
            if (!files::write(tmp, data)) return reply(false, "\xC3\xA9" "criture impossible");
            std::string dirOut, err;
            const bool ok = installSkin(tmp, dirOut, err);
            files::removeFile(tmp);
            return ok ? reply(true, "install\xC3\xA9 dans RAW 2", "path", dirOut) : reply(false, err);
        });
        // enregistre le .raw2skin là où l'utilisateur le choisit
        w.bind("raw2SaveAs", [win](const std::string& req) -> std::string {
            json::Value a;
            if (!json::Value::parse(req, a) || a.size() < 2) return reply(false, "requ\xC3\xAAte invalide");
            const std::string path = skinstudio::saveFileDialog(win, a[(size_t)0].str());
            if (path.empty()) return reply(false, "annul\xC3\xA9");
            std::vector<unsigned char> data;
            if (!b64decode(a[(size_t)1].str(), data) || !files::write(path, data)) return reply(false, "\xC3\xA9" "criture impossible");
            return reply(true, "enregistr\xC3\xA9", "path", path);
        });
        // ouvre un skin ou un fond : nom et contenu (base64) rendus à la page
        w.bind("raw2Open", [win](const std::string& req) -> std::string {
            json::Value a;
            json::Value::parse(req, a);
            const bool media = a.size() > 0 && a[(size_t)0].str() == "media";
            const std::string path = skinstudio::openFileDialog(win, media ? skinstudio::Kind::Media : skinstudio::Kind::Skin);
            if (path.empty()) return reply(false, "annul\xC3\xA9");
            std::vector<unsigned char> data;
            if (!files::read(path, data)) return reply(false, "fichier illisible");
            json::Value v = json::Value::object();
            v.set("ok", true);
            v.set("name", files::baseName(path));
            v.set("data", b64encode(data));
            return v.dump();
        });
        w.bind("raw2ShowSkins", [](const std::string&) -> std::string {
            const std::string d = files::join(files::raw2Dir(), "Skins");
            files::makeDirs(d);
            files::openFolder(d);
            return reply(true, d);
        });
#ifdef _WIN32
        w.navigate(fileUrl(htmlPath));  // WebView2 : NavigateToString est limité à 2 Mo
#else
        w.set_html(std::string((const char*)page->data, page->size));
#endif
        w.run();
    } catch (const webview::exception& e) {
#ifdef _WIN32
        // moteur WebView2 absent : le studio s'ouvre dans le navigateur
        MessageBoxW(nullptr,
                    L"Le moteur WebView2 de Microsoft est introuvable.\n"
                    L"ABRASION Skin Studio s'ouvre dans ton navigateur (même studio ; les skins se téléchargent,\n"
                    L"glisse-les ensuite sur RAW 2).\n\nPour l'application : installe « Microsoft Edge WebView2 Runtime ».",
                    L"ABRASION Skin Studio", MB_ICONINFORMATION);
        ShellExecuteW(nullptr, L"open", files::widen(htmlPath).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#endif
        files::logLine(std::string("Skin Studio : ") + e.what());
        return 1;
    }
    return 0;
}

} // namespace

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) { return run(); }
#else
int main() { return run(); }
#endif
