#pragma once

#include "Types.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace madora {
namespace fs = std::filesystem;

// Small JSON reader for the PortMaster catalogue. It deliberately reads the
// official HarbourMaster-generated ports.json instead of maintaining a second
// hand-written port database in Madora.
class PortMasterStore {
    struct Json {
        enum class Kind { Null, String, Number, Boolean, Object, Array } kind = Kind::Null;
        std::string value;
        std::map<std::string, Json> object;
        std::vector<Json> array;
        const Json& get(const std::string& key) const {
            static const Json empty;
            auto it = object.find(key);
            return it == object.end() ? empty : it->second;
        }
        std::string string() const { return value; }
    };

    class Parser {
        const std::string& s;
        size_t p = 0;
        void ws() { while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) ++p; }
        bool take(char c) { ws(); if (p < s.size() && s[p] == c) { ++p; return true; } return false; }
        static void appendUtf8(std::string& out, unsigned int cp) {
            if (cp <= 0x7f) out.push_back(static_cast<char>(cp));
            else if (cp <= 0x7ff) { out.push_back(static_cast<char>(0xc0 | (cp >> 6))); out.push_back(static_cast<char>(0x80 | (cp & 0x3f))); }
            else { out.push_back(static_cast<char>(0xe0 | (cp >> 12))); out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f))); out.push_back(static_cast<char>(0x80 | (cp & 0x3f))); }
        }
        std::string parseString() {
            std::string out;
            if (!take('"')) return out;
            while (p < s.size()) {
                char c = s[p++];
                if (c == '"') break;
                if (c != '\\') { out.push_back(c); continue; }
                if (p >= s.size()) break;
                c = s[p++];
                switch (c) {
                    case '"': case '\\': case '/': out.push_back(c); break;
                    case 'b': out.push_back('\b'); break; case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break; case 'r': out.push_back('\r'); break; case 't': out.push_back('\t'); break;
                    case 'u': {
                        if (p + 4 > s.size()) break;
                        unsigned int cp = 0;
                        for (int i = 0; i < 4; ++i) { char h = s[p++]; cp <<= 4; if (h >= '0' && h <= '9') cp |= h - '0'; else if (h >= 'a' && h <= 'f') cp |= h - 'a' + 10; else if (h >= 'A' && h <= 'F') cp |= h - 'A' + 10; }
                        appendUtf8(out, cp); break;
                    }
                    default: out.push_back(c); break;
                }
            }
            return out;
        }
        Json value() {
            ws(); Json v;
            if (p >= s.size()) return v;
            if (s[p] == '"') { v.kind = Json::Kind::String; v.value = parseString(); return v; }
            if (take('{')) {
                v.kind = Json::Kind::Object;
                while (!take('}')) { ws(); if (p >= s.size()) break; std::string k = parseString(); if (!take(':')) break; v.object.emplace(std::move(k), value()); if (!take(',')) { take('}'); break; } }
                return v;
            }
            if (take('[')) {
                v.kind = Json::Kind::Array;
                while (!take(']')) { ws(); if (p >= s.size()) break; v.array.push_back(value()); if (!take(',')) { take(']'); break; } }
                return v;
            }
            size_t begin = p;
            while (p < s.size() && s[p] != ',' && s[p] != ']' && s[p] != '}' && !std::isspace(static_cast<unsigned char>(s[p]))) ++p;
            v.value = s.substr(begin, p - begin);
            if (v.value == "true" || v.value == "false") v.kind = Json::Kind::Boolean;
            else if (!v.value.empty() && (std::isdigit(static_cast<unsigned char>(v.value[0])) || v.value[0] == '-')) v.kind = Json::Kind::Number;
            return v;
        }
    public:
        explicit Parser(const std::string& text) : s(text) {}
        Json parse() { return value(); }
    };

    static std::string shellQuote(const std::string& s) {
        std::string out = "'";
        for (char c : s) { if (c == '\'') out += "'\\''"; else out += c; }
        return out + "'";
    }
    static std::string normalize(std::string s) {
        std::string out;
        for (unsigned char c : s) if (std::isalnum(c)) out.push_back(static_cast<char>(std::tolower(c)));
        return out;
    }
    static std::string findHarbourmaster(const std::string& portsDir) {
        std::vector<std::string> candidates = {
            portsDir + "/PortMaster/harbourmaster",
            "/roms/ports/PortMaster/harbourmaster",
            "/roms2/ports/PortMaster/harbourmaster",
            "/roms/tools/PortMaster/harbourmaster",
            "/roms2/tools/PortMaster/harbourmaster",
            "/opt/system/Tools/PortMaster/harbourmaster",
            "/opt/tools/PortMaster/harbourmaster",
            "/mnt/SDCARD/Apps/PortMaster/harbourmaster",
            "/mnt/SDCARD/Persistent/portmaster/PortMaster/harbourmaster"
        };
        for (const auto& path : candidates) if (fs::is_regular_file(path)) return path;
        return {};
    }
    static int run(const std::string& cli, const std::string& portsDir, const std::string& command, const std::string& arg = {}) {
        const std::string toolDir = fs::path(cli).parent_path().parent_path().string();
        std::string cmd = "HM_TOOLS_DIR=" + shellQuote(toolDir) +
            " HM_PORTS_DIR=" + shellQuote(portsDir) +
            " HM_SCRIPTS_DIR=" + shellQuote(portsDir) + " " + shellQuote(cli) +
            " --quiet --no-colour --no-log " + command;
        if (!arg.empty()) cmd += " " + shellQuote(arg);
        cmd += " >/tmp/madora-portmaster.log 2>&1";
        return std::system(cmd.c_str());
    }
    static std::string fieldString(const Json& j, const std::string& key) { return j.get(key).string(); }

public:
    static bool loadOfficialCatalog(const std::string& portsDir, std::vector<StoreEntry>& entries, std::string& error) {
        const std::string cli = findHarbourmaster(portsDir);
        const std::string file = "/tmp/madora-portmaster-ports.json";
        const fs::path cachePath = fs::path(portsDir).parent_path() / "madora" / "cache" / "portmaster-ports.json";
        std::string raw;
        bool freshCatalog = false;
        if (!cli.empty()) {
            std::error_code ec;
            fs::remove(file, ec);
            if (run(cli, portsDir, "update", "pm") == 0 &&
                run(cli, portsDir, "ports.json", file) == 0 && fs::is_regular_file(file)) {
                std::ifstream downloaded(file, std::ios::binary);
                raw.assign(std::istreambuf_iterator<char>(downloaded), std::istreambuf_iterator<char>());
                freshCatalog = !raw.empty();
            }
        }
        // Keep the last valid official catalogue on the SD card so the store
        // can still open and search while the console is offline.
        if (raw.empty() && fs::is_regular_file(cachePath)) {
            std::ifstream cached(cachePath, std::ios::binary);
            raw.assign(std::istreambuf_iterator<char>(cached), std::istreambuf_iterator<char>());
            if (!raw.empty()) error = "Sin conexión: mostrando el último catálogo guardado";
        }
        if (raw.empty()) {
            error = cli.empty()
                ? "PortMaster aún no está instalado y no hay catálogo guardado"
                : "No hubo conexión y todavía no hay un catálogo guardado";
            return false;
        }
        Json root = Parser(raw).parse();
        const Json& ports = root.get("ports");
        if (ports.kind != Json::Kind::Array) { error = "PortMaster devolvió un catálogo no válido"; return false; }

        entries.clear();
        for (const auto& port : ports.array) {
            StoreEntry e;
            e.id = fieldString(port, "name");
            if (e.id.size() > 4 && e.id.substr(e.id.size() - 4) == ".zip") e.id.resize(e.id.size() - 4);
            const Json& attr = port.get("attr");
            e.name = fieldString(attr, "title");
            if (e.name.empty()) e.name = e.id;
            e.description = fieldString(attr, "desc");
            e.version = fieldString(port, "date_updated");
            if (e.version.empty()) e.version = "PortMaster";
            e.downloadUrl = fieldString(port, "download_url");
            e.category = "games";
            e.iconPath.clear();
            const Json& porter = attr.get("porter");
            if (porter.kind == Json::Kind::Array) {
                for (const auto& name : porter.array) { if (!e.author.empty()) e.author += ", "; e.author += name.string(); }
            } else e.author = porter.string();
            if (e.id.empty() || e.downloadUrl.rfind("https://", 0) != 0) continue;
            entries.push_back(std::move(e));
        }
        std::sort(entries.begin(), entries.end(), [](const StoreEntry& a, const StoreEntry& b) { return a.name < b.name; });
        if (entries.empty()) { error = "El catálogo oficial no contiene ports descargables"; return false; }

        if (freshCatalog) {
            error.clear();
            std::error_code ec;
            fs::create_directories(cachePath.parent_path(), ec);
            if (!ec) {
                std::ofstream cached(cachePath, std::ios::binary | std::ios::trunc);
                if (cached) cached << raw;
            }
        }

        std::vector<std::string> installed;
        if (fs::is_directory(portsDir)) {
            for (const auto& item : fs::directory_iterator(portsDir, fs::directory_options::skip_permission_denied)) {
                if (!item.is_regular_file() || item.path().extension() != ".sh") continue;
                installed.push_back(normalize(item.path().stem().string()));
            }
        }
        for (auto& e : entries) {
            const std::string id = normalize(e.id), name = normalize(e.name);
            e.installed = fs::is_directory(fs::path(portsDir) / e.id) ||
                          std::find(installed.begin(), installed.end(), id) != installed.end() ||
                          std::find(installed.begin(), installed.end(), name) != installed.end();
        }
        return true;
    }

    static bool install(const std::string& portsDir, const StoreEntry& entry, std::string& error) {
        const std::string cli = findHarbourmaster(portsDir);
        if (cli.empty()) { error = "PortMaster no está instalado en esta consola"; return false; }
        if (entry.downloadUrl.rfind("https://", 0) != 0) { error = "El enlace del paquete no es seguro"; return false; }
        if (run(cli, portsDir, "install", entry.downloadUrl) != 0) {
            error = "PortMaster no pudo instalar " + entry.name + "; revisa requisitos y conexión";
            return false;
        }
        return true;
    }
};

} // namespace madora
