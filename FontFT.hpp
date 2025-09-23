// Credit: Used ChatGPT for assistance

#ifndef FONTFT_HPP
#define FONTFT_HPP

#include <ft2build.h>
#include FT_FREETYPE_H
#include "GL.hpp" // for GLuint and GL enums
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

struct Glyph
{
    GLuint tex = 0;
    glm::ivec2 size = {0, 0};
    glm::ivec2 bearing = {0, 0}; // bitmap_left, bitmap_top
    float advance = 0.0f;        // in pixels
};

class FontFT
{
public:
    FontFT(const std::string &font_path, int pixel_size);
    ~FontFT();
    FT_Face get_ft_face() const { return ft_face; }
    const Glyph &get_glyph(FT_UInt glyph_index); // caches on demand
    int pixel_size() const { return pixel_size_; }

private:
    FT_Library ft_library = nullptr;
    FT_Face ft_face = nullptr;
    int pixel_size_ = 0;
    std::unordered_map<FT_UInt, Glyph> cache;
};

#endif
