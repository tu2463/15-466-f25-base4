// FontFT.hpp
#ifndef FONTFT_HPP
#define FONTFT_HPP

#include <ft2build.h>
#include FT_FREETYPE_H
// #include <GL/glew.h>
#include <string>
#include <map>

class FontFT {
public:
    FontFT(const std::string& font_path, int font_size);
    ~FontFT();

    GLuint get_texture_for_char(char c);
    void load_font(const std::string& font_path, int font_size);

private:
    FT_Library ft_library;
    FT_Face ft_face;
    std::map<char, GLuint> character_textures;
    GLuint load_char_texture(FT_UInt glyph_index);
};

#endif
