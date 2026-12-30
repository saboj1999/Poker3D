#pragma once
#include <Caldera/Engine/Caldera.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace workshop {
struct DisplayColor { uint8_t r{}, g{}, b{}; };
struct DisplayRect { float x{}, y{}, w{}, h{}; DisplayColor color{}; };
struct DisplayFrame { DisplayColor background{}; std::vector<DisplayRect> rects; };

// Owner-thread-only, between draws. Rectangles use normalized top-left canvas
// coordinates and opaque sRGB bytes. The GPU color target stores linear RGBA.
// The wrapper does not own Engine; explicitly detach before deleting the
// cabinet or rebuilding its scene. If Engine is destroyed first it retires
// its own callback/target; wrapper destruction never accesses Engine.
class CabinetDisplay {
public:
    static constexpr size_t MaxRects = 256;
    explicit CabinetDisplay(VkExtent2D size = {640,480}) : size_(size) {}
    CabinetDisplay(const CabinetDisplay&) = delete;
    CabinetDisplay& operator=(const CabinetDisplay&) = delete;

    bool attach(Caldera::Engine::Engine& engine, const Caldera::Engine::CalderaObject& screen) {
        if (engine_ || !size_.width || !size_.height || size_.width > 1280 || size_.height > 960)
            return false;
        uint32_t id = Invalid;
        try {
            state_->dirty = true;
            id = engine.addOffscreenSrgbUploadTarget(size_, [state = state_](VkCommandBuffer cmd, const auto& image) {
                render(cmd, image, *state);
            });
            if (id == Invalid) return false;
            if (!engine.setObjectOffscreenEmission(screen.getSceneId(), id)) {
                engine.removeOffscreenColorTarget(id);
                return false;
            }
        } catch (const std::exception&) {
            if (id != Invalid) engine.removeOffscreenColorTarget(id);
            return false;
        }
        engine_ = &engine;
        target_ = id;
        return true;
    }

    void detach(Caldera::Engine::Engine& engine) {
        if (engine_ != &engine) return;
        engine.removeOffscreenColorTarget(target_);
        target_ = Invalid;
        engine_ = nullptr;
    }

    bool setPixels(uint32_t width, uint32_t height, const uint8_t* rgba, size_t count) {
        if (!rgba || !width || !height || width > 1280 || height > 960 ||
            width != size_.width || height != size_.height ||
            count != static_cast<size_t>(width) * height * 4)
            return false;
        for (size_t i = 3; i < count; i += 4)
            if (rgba[i] != 255) return false;
        state_->pixels.assign(rgba, rgba + count);
        state_->dirty = true;
        return true;
    }

    bool setFrame(const DisplayFrame& frame) {
        if (frame.rects.size() > MaxRects) return false;
        State next{};
        next.background = linear(frame.background);
        for (const auto& r : frame.rects) {
            constexpr float edgeTolerance = 0.00001f;
            if (!std::isfinite(r.x) || !std::isfinite(r.y) ||
                !std::isfinite(r.w) || !std::isfinite(r.h) ||
                r.x < 0 || r.y < 0 || r.w <= 0 || r.h <= 0 ||
                r.x + r.w > 1.f + edgeTolerance || r.y + r.h > 1.f + edgeTolerance)
                return false;
            const auto x = pixel(r.x, size_.width), y = pixel(r.y, size_.height);
            const auto right = pixel(r.x+r.w, size_.width), bottom = pixel(r.y+r.h, size_.height);
            if (right == x || bottom == y) continue;
            auto& draw = next.draws[next.count++];
            draw.attachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            draw.attachment.clearValue = linear(r.color);
            draw.rect.rect.offset = {static_cast<int32_t>(x), static_cast<int32_t>(y)};
            draw.rect.rect.extent = {right-x, bottom-y};
            draw.rect.layerCount = 1;
        }
        *state_ = std::move(next); // last good frame stays intact on failure
        return true;
    }

private:
    static constexpr auto Invalid = Caldera::Graphics::MaterialDescriptor::UnassignedTexture;
    struct Draw { VkClearAttachment attachment{}; VkClearRect rect{}; };
    struct State {
        VkClearValue background{};
        std::array<Draw,MaxRects> draws{};
        size_t count{};
        std::vector<uint8_t> pixels;
        bool dirty = true;
    };
    static uint32_t pixel(float unit, uint32_t extent) {
        return static_cast<uint32_t>(std::lround(std::clamp(unit,0.f,1.f) * static_cast<float>(extent)));
    }
    static VkClearValue linear(DisplayColor c) {
        const auto channel = [](uint8_t byte) {
            const float s = static_cast<float>(byte) / 255.f;
            return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f)/1.055f, 2.4f);
        };
        VkClearValue value{};
        value.color.float32[0] = channel(c.r);
        value.color.float32[1] = channel(c.g);
        value.color.float32[2] = channel(c.b);
        value.color.float32[3] = 1.f;
        return value;
    }
    static void render(VkCommandBuffer cmd, const Caldera::Graphics::OffscreenColorTarget& image, State& state) {
        if (!state.dirty) return;
        if (!state.pixels.empty()) {
            image.uploadSrgb(cmd, state.pixels.data(), state.pixels.size());
            state.dirty = false;
            return;
        }
        image.begin(cmd, state.background);
        for(size_t i=0;i<state.count;++i) {
            const auto& draw = state.draws[i];
            vkCmdClearAttachments(cmd, 1, &draw.attachment, 1, &draw.rect);
        }
        image.end(cmd);
        state.dirty = false;
    }
    VkExtent2D size_{};
    std::shared_ptr<State> state_ = std::make_shared<State>();
    Caldera::Engine::Engine* engine_{};
    uint32_t target_ = Invalid;
};
}
