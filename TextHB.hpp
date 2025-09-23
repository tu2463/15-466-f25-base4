// Credit: Used ChatGPT for assistance

#ifndef TEXTHB_HPP
#define TEXTHB_HPP

#include <ft2build.h>
#include FT_FREETYPE_H
#include <hb.h>
#include <string>
#include <vector>

struct GlyphRun
{
    std::vector<hb_glyph_info_t> infos;
    std::vector<hb_glyph_position_t> poss;
};

class TextHB
{
public:
    explicit TextHB(FT_Face face);
    ~TextHB();
    GlyphRun shape(const std::string &utf8);

private:
    hb_font_t *hb_font = nullptr;
};

#endif