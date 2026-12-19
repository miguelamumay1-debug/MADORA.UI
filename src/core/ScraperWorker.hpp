#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace madora {
namespace fs = std::filesystem;

struct ScraperProgress {
    bool running = false;
    bool paused = false;
    bool cancelled = false;
    int completed = 0;
    int total = 0;
    std::string message;
};

struct ScrapedGameMetadata {
    std::string romPath;
    std::string title;
    std::string description;
    std::string developer;
    std::string genre;
    std::string year;
    std::string imagePath;
};

// Imports the metadata that EmulationStation already scraped into gamelist.xml.
// Kept off the SDL render thread; provider adapters can be added without coupling
// network work to the 60 FPS presentation loop.
class ScraperWorker {
public:
    ScraperWorker() = default;
    ~ScraperWorker() { cancel(); if (worker_.joinable()) worker_.join(); }
    ScraperWorker(const ScraperWorker&) = delete;
    ScraperWorker& operator=(const ScraperWorker&) = delete;

    bool start(const std::string& romsRoot, const std::string& cacheDir) {
        if (running_.load()) return false;
        if (worker_.joinable()) worker_.join();
        cancelRequested_.store(false);
        paused_.store(false);
        completed_.store(0);
        total_.store(0);
        running_.store(true);
        setMessage("Buscando gamelist.xml de EmulationStation…");
        worker_ = std::thread([this, romsRoot, cacheDir]() { run(romsRoot, cacheDir); });
        return true;
    }

    void togglePause() { if (running_.load()) paused_.store(!paused_.load()); }
    void cancel() { cancelRequested_.store(true); paused_.store(false); }

    ScraperProgress progress() const {
        ScraperProgress p;
        p.running = running_.load();
        p.paused = paused_.load();
        p.cancelled = cancelRequested_.load();
        p.completed = completed_.load();
        p.total = total_.load();
        std::lock_guard<std::mutex> lock(messageMutex_);
        p.message = message_;
        return p;
    }

private:
    std::atomic<bool> running_{false};
    std::atomic<bool> paused_{false};
    std::atomic<bool> cancelRequested_{false};
    std::atomic<int> completed_{0};
    std::atomic<int> total_{0};
    mutable std::mutex messageMutex_;
    std::string message_;
    std::thread worker_;

    void setMessage(const std::string& message) {
        std::lock_guard<std::mutex> lock(messageMutex_);
        message_ = message;
    }

    static std::string xmlValue(const std::string& xml, const std::string& tag) {
        const std::string open = "<" + tag + ">", close = "</" + tag + ">";
        const size_t begin = xml.find(open);
        if (begin == std::string::npos) return {};
        const size_t valueBegin = begin + open.size();
        const size_t end = xml.find(close, valueBegin);
        if (end == std::string::npos) return {};
        std::string value = xml.substr(valueBegin, end - valueBegin);
        const std::pair<const char*, const char*> entities[] = {
            {"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}
        };
        for (const auto& entity : entities) {
            size_t at = 0;
            while ((at = value.find(entity.first, at)) != std::string::npos) {
                value.replace(at, std::char_traits<char>::length(entity.first), entity.second);
                at += std::char_traits<char>::length(entity.second);
            }
        }
        return value;
    }

    static std::string jsonEscape(const std::string& value) {
        std::string out;
        out.reserve(value.size() + 8);
        for (unsigned char c : value) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default: if (c >= 0x20) out.push_back(static_cast<char>(c)); break;
            }
        }
        return out;
    }

    static std::string stableKey(const std::string& path) {
        uint64_t hash = 1469598103934665603ull;
        for (unsigned char c : path) { hash ^= c; hash *= 1099511628211ull; }
        std::ostringstream out;
        out << std::hex << hash;
        return out.str();
    }

    static std::string makeThumbnail(const std::string& source, const fs::path& thumbnailDir,
                                     const std::string& romPath) {
        if (source.empty() || !fs::is_regular_file(source)) return source;
        SDL_Surface* original = IMG_Load(source.c_str());
        if (!original) return source;
        const int longest = std::max(original->w, original->h);
        if (longest <= 256) { SDL_FreeSurface(original); return source; }
        const float scale = 256.0f / static_cast<float>(longest);
        const int width = std::max(1, static_cast<int>(original->w * scale));
        const int height = std::max(1, static_cast<int>(original->h * scale));
        SDL_Surface* preview = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
        if (!preview) { SDL_FreeSurface(original); return source; }
        if (SDL_BlitScaled(original, nullptr, preview, nullptr) != 0) {
            SDL_FreeSurface(preview);
            SDL_FreeSurface(original);
            return source;
        }
        SDL_FreeSurface(original);
        std::error_code ec;
        fs::create_directories(thumbnailDir, ec);
        if (ec) { SDL_FreeSurface(preview); return source; }
        const fs::path output = thumbnailDir / (stableKey(romPath) + ".png");
        const bool saved = IMG_SavePNG(preview, output.string().c_str()) == 0;
        SDL_FreeSurface(preview);
        return saved ? output.string() : source;
    }

    void run(const std::string& romsRoot, const std::string& cacheDir) {
        try {
            std::vector<ScrapedGameMetadata> records;
            std::error_code ec;
            if (!fs::is_directory(romsRoot, ec)) {
                setMessage("No se encontró la carpeta EASYROMS");
                running_.store(false);
                return;
            }
            for (const auto& system : fs::directory_iterator(romsRoot, fs::directory_options::skip_permission_denied, ec)) {
                while (paused_.load() && !cancelRequested_.load())
                    std::this_thread::sleep_for(std::chrono::milliseconds(40));
                if (cancelRequested_.load()) break;
                if (!system.is_directory(ec)) continue;
                const fs::path gamelist = system.path() / "gamelist.xml";
                if (!fs::is_regular_file(gamelist, ec)) continue;
                std::ifstream input(gamelist, std::ios::binary);
                if (!input) continue;
                const std::string xml((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
                size_t cursor = 0;
                while (!cancelRequested_.load()) {
                    while (paused_.load() && !cancelRequested_.load())
                        std::this_thread::sleep_for(std::chrono::milliseconds(40));
                    if (cancelRequested_.load()) break;
                    const size_t begin = xml.find("<game>", cursor);
                    if (begin == std::string::npos) break;
                    const size_t end = xml.find("</game>", begin);
                    if (end == std::string::npos) break;
                    const std::string block = xml.substr(begin, end + 7 - begin);
                    cursor = end + 7;
                    ScrapedGameMetadata item;
                    const std::string rel = xmlValue(block, "path");
                    item.romPath = rel.empty() ? std::string{} : (fs::path(rel).is_absolute() ? fs::path(rel) : system.path() / rel).lexically_normal().string();
                    item.title = xmlValue(block, "name");
                    item.description = xmlValue(block, "desc");
                    item.developer = xmlValue(block, "developer");
                    item.genre = xmlValue(block, "genre");
                    const std::string date = xmlValue(block, "releasedate");
                    if (date.size() >= 4) item.year = date.substr(0, 4);
                    const std::string image = xmlValue(block, "image");
                    if (!image.empty()) item.imagePath = (fs::path(image).is_absolute() ? fs::path(image) : system.path() / image).lexically_normal().string();
                    if (!item.romPath.empty() && !item.title.empty()) {
                        records.push_back(std::move(item));
                        if (records.size() % 16 == 0)
                            setMessage("Leyendo gamelists de EmulationStation · " + std::to_string(records.size()) + " juegos encontrados");
                    }
                }
            }

            total_.store(static_cast<int>(records.size()));
            fs::create_directories(cacheDir, ec);
            if (ec) throw std::runtime_error("No se pudo crear la caché local");
            const fs::path thumbnailDir = fs::path(cacheDir) / "thumbnails";
            const fs::path target = fs::path(cacheDir) / "scraper-index.json";
            const fs::path temporary = target.string() + ".tmp";
            std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
            if (!output) throw std::runtime_error("No se pudo guardar el índice de metadatos");
            output << "{\n  \"source\": \"EmulationStation\",\n  \"games\": {\n";
            bool first = true;
            for (const auto& item : records) {
                while (paused_.load() && !cancelRequested_.load()) std::this_thread::sleep_for(std::chrono::milliseconds(40));
                if (cancelRequested_.load()) break;
                const std::string thumbnail = makeThumbnail(item.imagePath, thumbnailDir, item.romPath);
                if (!first) output << ",\n";
                first = false;
                output << "    \"" << stableKey(item.romPath) << "\": {"
                       << "\"path\":\"" << jsonEscape(item.romPath) << "\","
                       << "\"title\":\"" << jsonEscape(item.title) << "\","
                       << "\"description\":\"" << jsonEscape(item.description) << "\","
                       << "\"developer\":\"" << jsonEscape(item.developer) << "\","
                       << "\"genre\":\"" << jsonEscape(item.genre) << "\","
                       << "\"year\":\"" << jsonEscape(item.year) << "\","
                       << "\"image\":\"" << jsonEscape(thumbnail) << "\"}";
                completed_.fetch_add(1);
                setMessage("Indexando metadatos locales de EmulationStation…");
            }
            output << "\n  }\n}\n";
            output.close();
            if (cancelRequested_.load()) {
                fs::remove(temporary, ec);
                setMessage("Importación cancelada");
            } else {
                fs::rename(temporary, target, ec);
                if (ec) {
                    fs::remove(target, ec);
                    ec.clear();
                    fs::rename(temporary, target, ec);
                }
                if (ec) throw std::runtime_error("No se pudo finalizar el índice local");
                setMessage(records.empty() ? "No hay gamelist.xml con metadatos; usa el scraper de EmulationStation" :
                           "Metadatos guardados en madora/cache/scraper-index.json");
            }
        } catch (const std::exception& ex) {
            setMessage(ex.what());
        }
        running_.store(false);
    }
};

} // namespace madora
