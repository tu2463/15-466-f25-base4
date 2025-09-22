// TextHB.cpp
#include "TextHB.hpp"
#include "FontFT.hpp"
#include <stdexcept>

TextHB::TextHB() : hb_font(nullptr) {}

TextHB::~TextHB() {
    if (hb_font) {
        hb_font_destroy(hb_font);
    }
}

std::vector<hb_glyph_info_t> TextHB::shape_text(const std::string& text, FontFT& font) {
    hb_buffer_t* buffer = hb_buffer_create();
    hb_buffer_add_utf8(buffer, text.c_str(), -1, 0, -1);
    hb_buffer_guess_segment_properties(buffer);

    hb_font = hb_font_create_from_face(font.get_face());

    hb_shape(hb_font, buffer, NULL, 0);
    unsigned int len = hb_buffer_get_length(buffer);
    std::vector<hb_glyph_info_t> glyph_info(len);
    hb_buffer_get_glyph_infos(buffer, 0);
    hb_buffer_destroy(buffer);

    return glyph_info;
}
