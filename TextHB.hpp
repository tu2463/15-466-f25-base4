// TextHB.hpp
#ifndef TEXTHB_HPP
#define TEXTHB_HPP

// #include <harfbuzz/hb.h>
#include <string>
#include <vector>

class TextHB {
public:
    TextHB();
    ~TextHB();

    std::vector<hb_glyph_info_t> shape_text(const std::string& text, FontFT& font);

private:
    hb_font_t* hb_font;
};

#endif
