#include "libs/crosscreaseChat.h"
#include "libs/crosscreaseOnline.h"
#include "libs/controller.h"
#include "loader/systemContent.h"
#include "imgui.h"

#include <SDL3/SDL.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>
#include <limits>
#include <stdexcept>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#endif

namespace Libs::CrossCreaseChat {
namespace {
using Clock = std::chrono::steady_clock;
using Json = nlohmann::json;
constexpr const char* URL = "https://update.layer.ea.com/crosscrease/match-chat/v1";
struct Message { int64_t id; std::string text; };
std::mutex mutex;
std::condition_variable wake;
std::jthread worker;
SDL_Window* window = nullptr; // Used only by the SDL input thread.
bool enabled = false, typing = false, sending = false, select_all = false, opening_t = false;
bool shown = false;
Clock::time_point last_activity = Clock::now();
std::string channel, label, draft, draft_channel, nonce, notice;
size_t caret = 0;
int64_t cursor = 0;
Clock::time_point last_reply = Clock::now();
uint64_t revision = 0, sequence = 0;
std::optional<Json> pending;
std::deque<Message> messages;
std::unordered_set<SDL_Keycode> swallowed_keys;

std::string Sign(const std::string& key, const std::string& text) {
#if defined(_WIN32)
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    unsigned char digest[32]{};
    bool ok = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) >= 0;
    if (ok) ok = BCryptCreateHash(algorithm, &hash, nullptr, 0,
        reinterpret_cast<PUCHAR>(const_cast<char*>(key.data())), static_cast<ULONG>(key.size()), 0) >= 0;
    if (ok) ok = BCryptHashData(hash, reinterpret_cast<PUCHAR>(const_cast<char*>(text.data())), static_cast<ULONG>(text.size()), 0) >= 0;
    if (ok) ok = BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0;
    if (hash) BCryptDestroyHash(hash);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    if (!ok) return {};
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (unsigned char byte : digest) { result += hex[byte >> 4]; result += hex[byte & 15]; }
    return result;
#else
    return {}; // No chat activation until this platform has a native signer.
#endif
}

size_t Previous(const std::string& text, size_t at) {
    if (at) --at;
    while (at && (static_cast<unsigned char>(text[at]) & 0xc0) == 0x80) --at;
    return at;
}
size_t Next(const std::string& text, size_t at) {
    if (at < text.size()) ++at;
    while (at < text.size() && (static_cast<unsigned char>(text[at]) & 0xc0) == 0x80) ++at;
    return at;
}
bool ValidText(const std::string& text) {
    if (text.size() > 960) return false;
    size_t count = 0;
    for (unsigned char c : text) {
        if (c < 32 || c == 127) return false;
        if ((c & 0xc0) != 0x80) ++count;
    }
    if (count > 240) return false;
    try { (void)Json(text).dump(); } catch (...) { return false; }
    return true;
}
void Insert(const char* text) {
    if (!text) return;
    std::string value = select_all ? std::string{} : draft;
    size_t position = select_all ? 0 : caret;
    value.insert(position, text);
    if (!ValidText(value)) { notice = "Messages can contain up to 240 characters."; return; }
    draft = std::move(value); caret = position + std::char_traits<char>::length(text);
    select_all = false; nonce.clear(); notice.clear(); last_activity = Clock::now(); ++revision;
}
void CloseInput(bool stop_text = true) {
    if (!typing) return;
    typing = false; opening_t = false; select_all = false; ++revision;
    if (stop_text && window) SDL_StopTextInput(window);
    Controller::ResetInputState();
}
void Poll(std::stop_token stop, std::string auth) {
    while (!stop.stop_requested()) {
        Json request;
        bool is_send;
        {
            std::lock_guard lock(mutex);
            is_send = pending.has_value();
            request = is_send ? std::move(*pending) : Json{{"op", "state"}, {"after", cursor}};
            pending.reset();
        }
        CrossCreaseOnline::HttpExchange exchange;
        exchange.method = "POST"; exchange.url = URL;
        exchange.headers = {{"Content-Type", "application/json"}};
        const auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        const std::string payload = request.dump(-1, ' ', true);
        const std::string signature = Sign(auth, "crosscrease-match-chat-v1\n" + std::to_string(timestamp) + "\n" + payload);
        exchange.body = Json{{"onlineId", CrossCreaseOnline::OnlineId("")}, {"time", timestamp},
                             {"payload", payload}, {"signature", signature}}.dump();
        exchange.connect_timeout_ms = 2000; exchange.recv_timeout_ms = 2000;
        CrossCreaseOnline::HttpPerform(&exchange); // Worker only; never the render/input thread.
        bool repoll = false;
        {
            std::lock_guard lock(mutex);
            if (is_send) sending = false;
            try {
                if (exchange.error != CrossCreaseOnline::HttpExchange::Error::None ||
                    exchange.response_body.size() > 65536) throw std::runtime_error("transport");
                const auto response = Json::parse(exchange.response_body);
                if (exchange.status != 200) {
                    if (typing || is_send) notice = response.value("error", "Chat unavailable. Try again.").substr(0, 120);
                    if (exchange.status == 401) { channel.clear(); messages.clear(); cursor = 0; }
                } else {
                    last_reply = Clock::now();
                    const auto& room = response.at("channel");
                    const std::string next_channel = room.is_null() ? "" : room.at("id").get<std::string>();
                    const std::string next_label = room.is_null() ? "" : room.at("label").get<std::string>();
                    if (next_channel.size() > 100 || next_label.size() > 32 || !response.at("messages").is_array() ||
                        response.at("messages").size() > 20) throw std::runtime_error("shape");
                    repoll = channel != next_channel && !next_channel.empty();
                    if (channel != next_channel) { messages.clear(); cursor = 0; if (draft.empty()) notice.clear(); }
                    channel = next_channel; label = next_label;
                    if (!repoll) cursor = response.at("cursor").get<int64_t>();
                    for (const auto& row : response.at("messages")) {
                        const auto id = row.at("id").get<int64_t>();
                        const auto name = row.at("name").get<std::string>();
                        const auto text = row.at("text").get<std::string>();
                        if (id <= 0 || name.size() > 64 || !ValidText(name) || !ValidText(text)) continue;
                        if (std::none_of(messages.begin(), messages.end(), [id](const auto& m) { return m.id == id; })) {
                            messages.push_back({id, name + ": " + text});
                            if (shown) last_activity = Clock::now();
                        }
                    }
                    while (messages.size() > 20) messages.pop_front();
                    if (is_send) {
                        if (draft == request.at("text").get<std::string>()) { draft.clear(); caret = 0; nonce.clear(); }
                        notice.clear();
                    }
                }
            } catch (...) {
                if (Clock::now() - last_reply > std::chrono::seconds(5)) { channel.clear(); messages.clear(); cursor = 0; }
                if (typing || is_send) notice = "Chat unavailable. Your draft is kept; press T to retry.";
            }
            ++revision;
        }
        if (!repoll) {
            std::unique_lock lock(mutex);
            wake.wait_for(lock, std::chrono::seconds(1), [&] { return stop.stop_requested() || pending.has_value(); });
        }
    }
}
} // namespace

void Initialize(SDL_Window* target) {
    std::string title;
    if (!CrossCreaseOnline::Enabled() || !Loader::SystemContentParamSfoGetString("TITLE_ID", &title) ||
        title != "PPSA34063" || CrossCreaseOnline::HttpRouteFor(URL) != CrossCreaseOnline::HttpRoute::Gateway) return;
    char auth[257]{};
    if (!CrossCreaseOnline::AuthorizationCode("crosscrease-chat", auth, sizeof(auth), nullptr)) return;
    if (Sign(auth, "crosscrease-chat-signer-check").empty()) return;
    window = target;
    { std::lock_guard lock(mutex); enabled = true; }
    worker = std::jthread(Poll, std::string(auth));
}
void Shutdown() {
    worker.request_stop(); wake.notify_all();
    if (worker.joinable()) worker.join();
    std::lock_guard lock(mutex);
    CloseInput(); shown = false; enabled = false; window = nullptr; messages.clear(); channel.clear();
}
bool Typing() { std::lock_guard lock(mutex); return typing; }
void Suspend() { std::lock_guard lock(mutex); shown = false; CloseInput(false); }
void Tick() {
    std::lock_guard lock(mutex);
    if (shown && Clock::now() - last_activity >= std::chrono::seconds(15)) {
        shown = false; CloseInput(); ++revision;
    }
}
bool Visible() { std::lock_guard lock(mutex); return enabled && shown; }
uint64_t Revision() { std::lock_guard lock(mutex); return revision + (enabled && shown ?
    static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count() / 250) : 0); }

bool ProcessInput(const SDL_Event& event) {
    std::lock_guard lock(mutex);
    if (!enabled) return false;
    if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) { shown = false; CloseInput(); return false; }
    if (event.type == SDL_EVENT_KEY_UP) {
        if (event.key.key == SDLK_T) opening_t = false;
        if (swallowed_keys.erase(event.key.key)) return true;
    }
    if (!typing) {
        if (event.type != SDL_EVENT_KEY_DOWN || event.key.key != SDLK_T || event.key.repeat ||
            (event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))) return false;
        typing = true; shown = true; last_activity = Clock::now(); opening_t = true; draft_channel = channel; caret = draft.size();
        swallowed_keys.insert(SDLK_T); Controller::ResetInputState(); SDL_StartTextInput(window);
        notice = channel.empty() ? "Join an online match or CHEL party to chat." : ""; ++revision;
        return true;
    }
    if (event.type == SDL_EVENT_TEXT_INPUT) {
        if (!(opening_t && (std::string(event.text.text) == "t" || std::string(event.text.text) == "T"))) Insert(event.text.text);
        return true;
    }
    if (event.type == SDL_EVENT_KEY_DOWN) {
        swallowed_keys.insert(event.key.key);
        last_activity = Clock::now();
        const auto key = event.key.key;
        if (key == SDLK_ESCAPE) { draft.clear(); caret = 0; nonce.clear(); notice.clear(); shown = false; CloseInput(); }
        else if ((event.key.mod & SDL_KMOD_CTRL) && key == SDLK_A) select_all = true;
        else if ((event.key.mod & SDL_KMOD_CTRL) && key == SDLK_V) {
            char* text = SDL_GetClipboardText(); Insert(text); SDL_free(text);
        } else if (key == SDLK_BACKSPACE || key == SDLK_DELETE) {
            if (select_all) { draft.clear(); caret = 0; }
            else if (key == SDLK_BACKSPACE && caret) { size_t prior = Previous(draft, caret); draft.erase(prior, caret - prior); caret = prior; }
            else if (key == SDLK_DELETE && caret < draft.size()) draft.erase(caret, Next(draft, caret) - caret);
            select_all = false; nonce.clear(); ++revision;
        } else if (key == SDLK_LEFT) { caret = Previous(draft, caret); select_all = false; }
        else if (key == SDLK_RIGHT) { caret = Next(draft, caret); select_all = false; }
        else if (key == SDLK_HOME) { caret = 0; select_all = false; }
        else if (key == SDLK_END) { caret = draft.size(); select_all = false; }
        else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && !event.key.repeat && !sending && !draft.empty()) {
            if (channel.empty() || channel != draft_channel) notice = "Your match or party changed. Close and reopen chat.";
            else {
                if (nonce.empty()) nonce = std::to_string(Clock::now().time_since_epoch().count()) + "-" + std::to_string(++sequence);
                pending = Json{{"op", "send"}, {"channel", draft_channel}, {"after", cursor}, {"nonce", nonce}, {"text", draft}};
                sending = true; CloseInput(); wake.notify_one();
            }
        }
        return true;
    }
    return event.type == SDL_EVENT_KEY_UP || event.type == SDL_EVENT_TEXT_EDITING ||
           event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
           event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_WHEEL ||
           event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_UP ||
           event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION;
}

void Draw(float width, float height) {
    std::lock_guard lock(mutex);
    if (!enabled || !shown) return;
    const float scale = std::clamp(height / 1080.0f, 0.65f, 2.0f);
    const float font = 24 * scale, padding = 12 * scale, wrap = std::min(540 * scale, width * .42f);
    std::vector<std::pair<std::string, float>> lines;
    float total = 0;
    for (auto it = messages.rbegin(); it != messages.rend(); ++it) {
        float size = ImGui::GetFont()->CalcTextSizeA(font, std::numeric_limits<float>::max(), wrap, it->text.c_str()).y + 6 * scale;
        if (total + size > 230 * scale) break;
        lines.emplace_back(it->text, size); total += size;
    }
    std::string title = "CrossCrease | " + (label.empty() ? "Chat" : label);
    std::string entry;
    if (typing) {
        size_t start = caret, end = caret;
        int count = 0;
        while (count < 32 && start) { start = Previous(draft, start); ++count; }
        while (count < 38 && end < draft.size()) { end = Next(draft, end); ++count; }
        entry = (start ? "..." : "") + draft.substr(start, caret - start) + "|" + draft.substr(caret, end - caret);
    }
    const float extra = (typing ? 3 : 1) * (font + 5 * scale) + (!notice.empty() ? 2 * font : 0);
    const ImVec2 origin{24 * scale, std::max(80 * scale, height * .70f - total - extra)};
    auto* draw = ImGui::GetForegroundDrawList();
    float y = origin.y + padding;
    draw->AddText(nullptr, font, {origin.x + padding, y}, IM_COL32(0, 0, 0, 255), title.c_str());
    y += font + 5 * scale;
    for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
        draw->AddText(nullptr, font, {origin.x + padding, y}, IM_COL32(0, 0, 0, 255), it->first.c_str(), nullptr, wrap);
        y += it->second;
    }
    if (typing) {
        draw->AddText(nullptr, font, {origin.x + padding, y}, IM_COL32(0, 0, 0, 255), entry.c_str()); y += font + 5 * scale;
        draw->AddText(nullptr, font * .8f, {origin.x + padding, y}, IM_COL32(0, 0, 0, 255), "Enter: Send   Esc: Cancel"); y += font + 5 * scale;
    }
    if (!notice.empty()) draw->AddText(nullptr, font * .8f, {origin.x + padding, y}, IM_COL32(0, 0, 0, 255), notice.c_str(), nullptr, wrap);
}
} // namespace Libs::CrossCreaseChat
