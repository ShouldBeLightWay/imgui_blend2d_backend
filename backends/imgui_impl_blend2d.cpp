#include "backends/imgui_impl_blend2d.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
struct ImGui_ImplBlend2D_Texture
{
    const uint8_t *pixels = nullptr;
    int width = 0;
    int height = 0;
    int bytes_per_pixel = 0;
};

struct ImGui_ImplBlend2D_Data
{
    ImGui_ImplBlend2D_Texture font_texture;
};

struct PaintTarget
{
    uint32_t *pixels = nullptr;
    int width = 0;
    int height = 0;
    ImVec2 scale = ImVec2(1.0f, 1.0f);
    ImVec2 origin = ImVec2(0.0f, 0.0f);
};

struct ColorInt
{
    uint32_t a = 0;
    uint32_t b = 0;
    uint32_t g = 0;
    uint32_t r = 0;

    ColorInt() = default;

    explicit ColorInt(uint32_t value)
    {
        a = (value >> IM_COL32_A_SHIFT) & 0xFFu;
        b = (value >> IM_COL32_B_SHIFT) & 0xFFu;
        g = (value >> IM_COL32_G_SHIFT) & 0xFFu;
        r = (value >> IM_COL32_R_SHIFT) & 0xFFu;
    }

    uint32_t ToUint32() const
    {
        return (a << IM_COL32_A_SHIFT) | (b << IM_COL32_B_SHIFT) | (g << IM_COL32_G_SHIFT) | (r << IM_COL32_R_SHIFT);
    }
};

struct Barycentric
{
    float w0 = 0.0f;
    float w1 = 0.0f;
    float w2 = 0.0f;
};

ColorInt Blend(ColorInt target, ColorInt source)
{
    ColorInt result;
    result.b = (source.b * source.a + target.b * (255 - source.a)) / 255;
    result.g = (source.g * source.a + target.g * (255 - source.a)) / 255;
    result.r = (source.r * source.a + target.r * (255 - source.a)) / 255;
    result.a = 255;
    return result;
}

ImVec2 operator*(float factor, const ImVec2 &value)
{
    return ImVec2(factor * value.x, factor * value.y);
}

ImVec2 operator+(const ImVec2 &lhs, const ImVec2 &rhs)
{
    return ImVec2(lhs.x + rhs.x, lhs.y + rhs.y);
}

ImVec2 operator-(const ImVec2 &lhs, const ImVec2 &rhs)
{
    return ImVec2(lhs.x - rhs.x, lhs.y - rhs.y);
}

bool operator!=(const ImVec2 &lhs, const ImVec2 &rhs)
{
    return lhs.x != rhs.x || lhs.y != rhs.y;
}

ImVec4 operator*(float factor, const ImVec4 &value)
{
    return ImVec4(factor * value.x, factor * value.y, factor * value.z, factor * value.w);
}

ImVec4 operator+(const ImVec4 &lhs, const ImVec4 &rhs)
{
    return ImVec4(lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z, lhs.w + rhs.w);
}

Barycentric operator*(float factor, const Barycentric &value)
{
    return Barycentric{factor * value.w0, factor * value.w1, factor * value.w2};
}

Barycentric operator+(const Barycentric &lhs, const Barycentric &rhs)
{
    return Barycentric{lhs.w0 + rhs.w0, lhs.w1 + rhs.w1, lhs.w2 + rhs.w2};
}

void operator+=(Barycentric &lhs, const Barycentric &rhs)
{
    lhs.w0 += rhs.w0;
    lhs.w1 += rhs.w1;
    lhs.w2 += rhs.w2;
}

ImVec2 DrawPosToPixel(const PaintTarget &target, const ImVec2 &position)
{
    return ImVec2((position.x - target.origin.x) * target.scale.x, (position.y - target.origin.y) * target.scale.y);
}

ImVec4 ColorConvertU32ToFloat4(ImU32 color)
{
    const float scale = 1.0f / 255.0f;
    return ImVec4(((color >> IM_COL32_R_SHIFT) & 0xFF) * scale, ((color >> IM_COL32_G_SHIFT) & 0xFF) * scale,
                  ((color >> IM_COL32_B_SHIFT) & 0xFF) * scale, ((color >> IM_COL32_A_SHIFT) & 0xFF) * scale);
}

ImU32 ColorConvertFloat4ToU32(const ImVec4 &color)
{
    ImU32 output = 0;
    output |= uint32_t(color.x * 255.0f + 0.5f) << IM_COL32_R_SHIFT;
    output |= uint32_t(color.y * 255.0f + 0.5f) << IM_COL32_G_SHIFT;
    output |= uint32_t(color.z * 255.0f + 0.5f) << IM_COL32_B_SHIFT;
    output |= uint32_t(color.w * 255.0f + 0.5f) << IM_COL32_A_SHIFT;
    return output;
}

float Min3(float a, float b, float c)
{
    return std::min(a, std::min(b, c));
}

float Max3(float a, float b, float c)
{
    return std::max(a, std::max(b, c));
}

float Cross2D(const ImVec2 &a, const ImVec2 &b, const ImVec2 &point)
{
    return (b.x - a.x) * (point.y - a.y) - (b.y - a.y) * (point.x - a.x);
}

ImGui_ImplBlend2D_Data *ImGui_ImplBlend2D_GetBackendData()
{
    return static_cast<ImGui_ImplBlend2D_Data *>(ImGui::GetIO().BackendRendererUserData);
}

void ImGui_ImplBlend2D_UpdateFontTexture(ImGui_ImplBlend2D_Data &backend_data)
{
    ImGuiIO &io = ImGui::GetIO();
    unsigned char *pixels = nullptr;
    int width = 0;
    int height = 0;
    int bytes_per_pixel = 0;
    io.Fonts->GetTexDataAsAlpha8(&pixels, &width, &height, &bytes_per_pixel);

    backend_data.font_texture.pixels = pixels;
    backend_data.font_texture.width = width;
    backend_data.font_texture.height = height;
    backend_data.font_texture.bytes_per_pixel = bytes_per_pixel;
    io.Fonts->SetTexID((ImTextureID)(intptr_t)&backend_data.font_texture);
}

uint8_t SampleTextureAlpha(const ImGui_ImplBlend2D_Texture &texture, const ImVec2 &uv)
{
    int texture_x = static_cast<int>(uv.x * (texture.width - 1.0f) + 0.5f);
    int texture_y = static_cast<int>(uv.y * (texture.height - 1.0f) + 0.5f);

    texture_x = std::clamp(texture_x, 0, texture.width - 1);
    texture_y = std::clamp(texture_y, 0, texture.height - 1);

    return texture.pixels[(texture_y * texture.width + texture_x) * texture.bytes_per_pixel];
}

float SampleTextureAlphaLinear(const ImGui_ImplBlend2D_Texture &texture, const ImVec2 &uv)
{
    const float texture_x = std::clamp(uv.x, 0.0f, 1.0f) * (texture.width - 1.0f);
    const float texture_y = std::clamp(uv.y, 0.0f, 1.0f) * (texture.height - 1.0f);

    const int x0 = std::clamp(static_cast<int>(std::floor(texture_x)), 0, texture.width - 1);
    const int y0 = std::clamp(static_cast<int>(std::floor(texture_y)), 0, texture.height - 1);
    const int x1 = std::min(x0 + 1, texture.width - 1);
    const int y1 = std::min(y0 + 1, texture.height - 1);

    const float tx = texture_x - static_cast<float>(x0);
    const float ty = texture_y - static_cast<float>(y0);

    const float s00 = static_cast<float>(texture.pixels[(y0 * texture.width + x0) * texture.bytes_per_pixel]);
    const float s10 = static_cast<float>(texture.pixels[(y0 * texture.width + x1) * texture.bytes_per_pixel]);
    const float s01 = static_cast<float>(texture.pixels[(y1 * texture.width + x0) * texture.bytes_per_pixel]);
    const float s11 = static_cast<float>(texture.pixels[(y1 * texture.width + x1) * texture.bytes_per_pixel]);

    const float sx0 = s00 + (s10 - s00) * tx;
    const float sx1 = s01 + (s11 - s01) * tx;
    return sx0 + (sx1 - sx0) * ty;
}

bool IsFontTexture(const ImGui_ImplBlend2D_Texture *texture)
{
    const ImGui_ImplBlend2D_Data *backend_data = ImGui_ImplBlend2D_GetBackendData();
    return backend_data != nullptr && texture == &backend_data->font_texture;
}

void PaintFontRectangle(const PaintTarget &target, const ImGui_ImplBlend2D_Texture &texture, const ImVec4 &clip_rect,
                        const ImDrawVert &min_vertex, const ImDrawVert &max_vertex)
{
    const ImVec2 min_position = DrawPosToPixel(target, min_vertex.pos);
    const ImVec2 max_position = DrawPosToPixel(target, max_vertex.pos);

    float min_x = min_position.x;
    float min_y = min_position.y;
    float max_x = max_position.x;
    float max_y = max_position.y;

    min_x = std::max(min_x, (clip_rect.x - target.origin.x) * target.scale.x);
    min_y = std::max(min_y, (clip_rect.y - target.origin.y) * target.scale.y);
    max_x = std::min(max_x, (clip_rect.z - target.origin.x) * target.scale.x - 0.5f);
    max_y = std::min(max_y, (clip_rect.w - target.origin.y) * target.scale.y - 0.5f);

    int min_x_i = std::max(static_cast<int>(min_x), 0);
    int min_y_i = std::max(static_cast<int>(min_y), 0);
    int max_x_i = std::min(static_cast<int>(max_x + 1.0f), target.width);
    int max_y_i = std::min(static_cast<int>(max_y + 1.0f), target.height);
    if (min_x_i >= max_x_i || min_y_i >= max_y_i)
        return;

    const auto top_left = ImVec2(static_cast<float>(min_x_i) + 0.5f, static_cast<float>(min_y_i) + 0.5f);
    const ImVec2 delta_uv_per_pixel = ImVec2((max_vertex.uv.x - min_vertex.uv.x) / (max_position.x - min_position.x),
                                             (max_vertex.uv.y - min_vertex.uv.y) / (max_position.y - min_position.y));
    const ImVec2 uv_top_left = ImVec2(min_vertex.uv.x + (top_left.x - min_position.x) * delta_uv_per_pixel.x,
                                      min_vertex.uv.y + (top_left.y - min_position.y) * delta_uv_per_pixel.y);

    ImVec2 current_uv = uv_top_left;
    for (int y = min_y_i; y < max_y_i; ++y, current_uv.y += delta_uv_per_pixel.y)
    {
        current_uv.x = uv_top_left.x;
        for (int x = min_x_i; x < max_x_i; ++x, current_uv.x += delta_uv_per_pixel.x)
        {
            uint32_t &target_pixel = target.pixels[y * target.width + x];
            const uint8_t texel = SampleTextureAlpha(texture, current_uv);
            if (texel == 0)
                continue;
            if (texel == 255)
            {
                target_pixel = min_vertex.col;
                continue;
            }

            ColorInt source_color(min_vertex.col);
            source_color.a = source_color.a * texel / 255;
            target_pixel = Blend(ColorInt(target_pixel), source_color).ToUint32();
        }
    }
}

void PaintUniformTexturedRectangle(const PaintTarget &target, const ImGui_ImplBlend2D_Texture &texture,
                                   const ImVec4 &clip_rect, const ImDrawVert &min_vertex, const ImDrawVert &max_vertex)
{
    const ImVec2 min_position = DrawPosToPixel(target, min_vertex.pos);
    const ImVec2 max_position = DrawPosToPixel(target, max_vertex.pos);

    float min_x = min_position.x;
    float min_y = min_position.y;
    float max_x = max_position.x;
    float max_y = max_position.y;

    min_x = std::max(min_x, (clip_rect.x - target.origin.x) * target.scale.x);
    min_y = std::max(min_y, (clip_rect.y - target.origin.y) * target.scale.y);
    max_x = std::min(max_x, (clip_rect.z - target.origin.x) * target.scale.x - 0.5f);
    max_y = std::min(max_y, (clip_rect.w - target.origin.y) * target.scale.y - 0.5f);

    int min_x_i = std::max(static_cast<int>(min_x), 0);
    int min_y_i = std::max(static_cast<int>(min_y), 0);
    int max_x_i = std::min(static_cast<int>(max_x + 1.0f), target.width);
    int max_y_i = std::min(static_cast<int>(max_y + 1.0f), target.height);
    if (min_x_i >= max_x_i || min_y_i >= max_y_i)
        return;

    const auto top_left = ImVec2(static_cast<float>(min_x_i) + 0.5f, static_cast<float>(min_y_i) + 0.5f);
    const ImVec2 delta_uv_per_pixel = ImVec2((max_vertex.uv.x - min_vertex.uv.x) / (max_position.x - min_position.x),
                                             (max_vertex.uv.y - min_vertex.uv.y) / (max_position.y - min_position.y));
    const ImVec2 uv_top_left = ImVec2(min_vertex.uv.x + (top_left.x - min_position.x) * delta_uv_per_pixel.x,
                                      min_vertex.uv.y + (top_left.y - min_position.y) * delta_uv_per_pixel.y);

    ImVec2 current_uv = uv_top_left;
    for (int y = min_y_i; y < max_y_i; ++y, current_uv.y += delta_uv_per_pixel.y)
    {
        current_uv.x = uv_top_left.x;
        for (int x = min_x_i; x < max_x_i; ++x, current_uv.x += delta_uv_per_pixel.x)
        {
            uint32_t &target_pixel = target.pixels[y * target.width + x];
            const float texel = SampleTextureAlphaLinear(texture, current_uv);
            if (texel <= 0.0f)
                continue;
            if (texel >= 254.5f)
            {
                target_pixel = min_vertex.col;
                continue;
            }

            ColorInt source_color(min_vertex.col);
            source_color.a = static_cast<uint32_t>(source_color.a * texel / 255.0f + 0.5f);
            target_pixel = Blend(ColorInt(target_pixel), source_color).ToUint32();
        }
    }
}

void PaintTriangle(const PaintTarget &target, const ImGui_ImplBlend2D_Texture *texture, const ImVec4 &clip_rect,
                   const ImDrawVert &v0, const ImDrawVert &v1, const ImDrawVert &v2)
{
    const ImVec2 p0 = DrawPosToPixel(target, v0.pos);
    const ImVec2 p1 = DrawPosToPixel(target, v1.pos);
    const ImVec2 p2 = DrawPosToPixel(target, v2.pos);

    const float area = Cross2D(p0, p1, p2);
    if (area == 0.0f)
        return;

    float min_x = Min3(p0.x, p1.x, p2.x);
    float min_y = Min3(p0.y, p1.y, p2.y);
    float max_x = Max3(p0.x, p1.x, p2.x);
    float max_y = Max3(p0.y, p1.y, p2.y);

    min_x = std::max(min_x, (clip_rect.x - target.origin.x) * target.scale.x);
    min_y = std::max(min_y, (clip_rect.y - target.origin.y) * target.scale.y);
    max_x = std::min(max_x, (clip_rect.z - target.origin.x) * target.scale.x - 0.5f);
    max_y = std::min(max_y, (clip_rect.w - target.origin.y) * target.scale.y - 0.5f);

    int min_x_i = std::max(static_cast<int>(min_x), 0);
    int min_y_i = std::max(static_cast<int>(min_y), 0);
    int max_x_i = std::min(static_cast<int>(max_x + 1.0f), target.width);
    int max_y_i = std::min(static_cast<int>(max_y + 1.0f), target.height);
    if (min_x_i >= max_x_i || min_y_i >= max_y_i)
        return;

    const ImVec2 top_left = ImVec2(float(min_x_i) + 0.5f, float(min_y_i) + 0.5f);
    const ImVec2 dx = ImVec2(1.0f, 0.0f);
    const ImVec2 dy = ImVec2(0.0f, 1.0f);

    const float w0_top_left = Cross2D(p1, p2, top_left);
    const float w1_top_left = Cross2D(p2, p0, top_left);
    const float w2_top_left = Cross2D(p0, p1, top_left);

    const float w0_dx = Cross2D(p1, p2, top_left + dx) - w0_top_left;
    const float w1_dx = Cross2D(p2, p0, top_left + dx) - w1_top_left;
    const float w2_dx = Cross2D(p0, p1, top_left + dx) - w2_top_left;

    const float w0_dy = Cross2D(p1, p2, top_left + dy) - w0_top_left;
    const float w1_dy = Cross2D(p2, p0, top_left + dy) - w1_top_left;
    const float w2_dy = Cross2D(p0, p1, top_left + dy) - w2_top_left;

    const float inverse_area = 1.0f / area;
    Barycentric bary_row =
        Barycentric{w0_top_left * inverse_area, w1_top_left * inverse_area, w2_top_left * inverse_area};
    const Barycentric bary_dx = Barycentric{w0_dx * inverse_area, w1_dx * inverse_area, w2_dx * inverse_area};
    const Barycentric bary_dy = Barycentric{w0_dy * inverse_area, w1_dy * inverse_area, w2_dy * inverse_area};

    const bool has_uniform_color = v0.col == v1.col && v0.col == v2.col;
    const ImVec4 c0 = ColorConvertU32ToFloat4(v0.col);
    const ImVec4 c1 = ColorConvertU32ToFloat4(v1.col);
    const ImVec4 c2 = ColorConvertU32ToFloat4(v2.col);

    for (int y = min_y_i; y < max_y_i; ++y)
    {
        Barycentric bary = bary_row;
        bool seen_inside = false;

        for (int x = min_x_i; x < max_x_i; ++x)
        {
            const float w0 = bary.w0;
            const float w1 = bary.w1;
            const float w2 = bary.w2;
            bary += bary_dx;

            const bool inside =
                area > 0.0f ? (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f) : (w0 <= 0.0f && w1 <= 0.0f && w2 <= 0.0f);
            if (!inside)
            {
                if (seen_inside)
                    break;
                continue;
            }
            seen_inside = true;

            uint32_t &target_pixel = target.pixels[y * target.width + x];
            ImVec4 source_color = has_uniform_color ? c0 : (w0 * c0 + w1 * c1 + w2 * c2);

            if (texture != nullptr)
            {
                const ImVec2 uv = w0 * v0.uv + w1 * v1.uv + w2 * v2.uv;
                source_color.w *= SampleTextureAlphaLinear(*texture, uv) / 255.0f;
            }

            if (source_color.w <= 0.0f)
                continue;
            if (source_color.w >= 1.0f)
            {
                target_pixel = ColorConvertFloat4ToU32(source_color);
                continue;
            }

            const ImVec4 target_color = ColorConvertU32ToFloat4(target_pixel);
            const ImVec4 blended = source_color.w * source_color + (1.0f - source_color.w) * target_color;
            target_pixel = ColorConvertFloat4ToU32(blended);
        }

        bary_row += bary_dy;
    }
}

void PaintDrawCommand(const PaintTarget &target, const ImDrawVert *vertex_buffer, const ImDrawIdx *index_buffer,
                      const ImDrawCmd &draw_cmd)
{
    const auto *texture = reinterpret_cast<const ImGui_ImplBlend2D_Texture *>(draw_cmd.GetTexID());
    const bool texture_valid =
        texture != nullptr && texture->pixels != nullptr && texture->width > 0 && texture->height > 0;
    const bool is_font_texture = texture_valid && IsFontTexture(texture);
    const ImVec2 white_uv =
        texture_valid ? ImVec2(0.5f / texture->width, 0.5f / texture->height) : ImVec2(-1.0f, -1.0f);

    for (unsigned int index = 0; index + 2 < draw_cmd.ElemCount;)
    {
        const ImDrawVert &v0 = vertex_buffer[index_buffer[index + 0]];
        const ImDrawVert &v1 = vertex_buffer[index_buffer[index + 1]];
        const ImDrawVert &v2 = vertex_buffer[index_buffer[index + 2]];

        if (texture_valid && index + 6 <= draw_cmd.ElemCount && index_buffer[index + 3] == index_buffer[index + 0] &&
            index_buffer[index + 4] == index_buffer[index + 2])
        {
            const ImDrawVert &v3 = vertex_buffer[index_buffer[index + 5]];
            if (v0.pos.x == v3.pos.x && v1.pos.x == v2.pos.x && v0.pos.y == v1.pos.y && v2.pos.y == v3.pos.y &&
                v0.uv.x == v3.uv.x && v1.uv.x == v2.uv.x && v0.uv.y == v1.uv.y && v2.uv.y == v3.uv.y)
            {
                const bool uniform_color = v0.col == v1.col && v0.col == v2.col && v0.col == v3.col;
                const bool textured = v0.uv != white_uv || v1.uv != white_uv || v2.uv != white_uv || v3.uv != white_uv;
                if (uniform_color && textured)
                {
                    if (is_font_texture)
                        PaintFontRectangle(target, *texture, draw_cmd.ClipRect, v0, v2);
                    else
                        PaintUniformTexturedRectangle(target, *texture, draw_cmd.ClipRect, v0, v2);
                    index += 6;
                    continue;
                }
            }
        }

        const bool textured = texture_valid && (v0.uv != white_uv || v1.uv != white_uv || v2.uv != white_uv);
        PaintTriangle(target, textured ? texture : nullptr, draw_cmd.ClipRect, v0, v1, v2);
        index += 3;
    }
}
} // namespace

bool ImGui_ImplBlend2D_Init()
{
    ImGuiIO &io = ImGui::GetIO();
    IM_ASSERT(io.BackendRendererUserData == nullptr && "Already initialized a renderer backend!");

    ImGui_ImplBlend2D_Data *backend_data = IM_NEW(ImGui_ImplBlend2D_Data)();
    io.BackendRendererUserData = backend_data;
    io.BackendRendererName = "imgui_impl_blend2d";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
    ImGui_ImplBlend2D_UpdateFontTexture(*backend_data);
    return true;
}

void ImGui_ImplBlend2D_Shutdown()
{
    ImGuiIO &io = ImGui::GetIO();
    ImGui_ImplBlend2D_Data *backend_data = ImGui_ImplBlend2D_GetBackendData();

    if (backend_data != nullptr)
    {
        if (io.Fonts != nullptr)
            io.Fonts->SetTexID(ImTextureID_Invalid);
        IM_DELETE(backend_data);
    }

    io.BackendRendererUserData = nullptr;
    io.BackendFlags &= ~ImGuiBackendFlags_RendererHasVtxOffset;
    io.BackendRendererName = nullptr;
}

void ImGui_ImplBlend2D_NewFrame()
{
    ImGui_ImplBlend2D_Data *backend_data = ImGui_ImplBlend2D_GetBackendData();
    IM_ASSERT(backend_data != nullptr && "Renderer backend not initialized");
    ImGui_ImplBlend2D_UpdateFontTexture(*backend_data);
}

void ImGui_ImplBlend2D_RenderDrawData(ImDrawData *draw_data, BLContext &context)
{
    if (draw_data == nullptr || draw_data->TotalVtxCount == 0)
        return;

    BLImage *target_image = context.target_image();
    if (target_image == nullptr)
        return;

    BLImageData image_data;
    if (target_image->get_data(&image_data) != BL_SUCCESS || image_data.pixel_data == nullptr)
        return;

    PaintTarget target;
    target.pixels = static_cast<uint32_t *>(image_data.pixel_data);
    target.width = image_data.size.w;
    target.height = image_data.size.h;
    target.scale = ImVec2(target.width / draw_data->DisplaySize.x, target.height / draw_data->DisplaySize.y);
    target.origin = draw_data->DisplayPos;

    for (int cmd_list_index = 0; cmd_list_index < draw_data->CmdListsCount; ++cmd_list_index)
    {
        const ImDrawList *draw_list = draw_data->CmdLists[cmd_list_index];

        for (const ImDrawCmd &draw_cmd : draw_list->CmdBuffer)
        {
            if (draw_cmd.UserCallback != nullptr)
            {
                draw_cmd.UserCallback(draw_list, &draw_cmd);
                continue;
            }

            const ImDrawIdx *index_buffer = draw_list->IdxBuffer.Data + draw_cmd.IdxOffset;
            const ImDrawVert *vertex_buffer = draw_list->VtxBuffer.Data + draw_cmd.VtxOffset;
            PaintDrawCommand(target, vertex_buffer, index_buffer, draw_cmd);
        }
    }
}
