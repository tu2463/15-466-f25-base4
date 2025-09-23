// FontFT.cpp
#include "FontFT.hpp"
#include <stdexcept>
#include <iostream>

FontFT::FontFT(const std::string &font_path, int font_size)
{
    if (FT_Init_FreeType(&ft_library))
    {
        throw std::runtime_error("Could not initialize FreeType library.");
    }

    if (FT_New_Face(ft_library, font_path.c_str(), 0, &ft_face))
    {
        throw std::runtime_error("Could not open font file.");
    }

    FT_Set_Pixel_Sizes(ft_face, 0, font_size);
    load_font(font_path, font_size);
}

FontFT::~FontFT()
{
    FT_Done_Face(ft_face);
    FT_Done_FreeType(ft_library);
}

void FontFT::load_font(const std::string &font_path, int font_size)
{
    for (char c = 32; c < 128; ++c)
    { // Load ASCII characters
        GLuint tex = get_texture_for_char(c);
        character_textures[c] = tex;
    }
}

GLuint FontFT::get_texture_for_char(char c)
{
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    FT_UInt glyph_index = FT_Get_Char_Index(ft_face, c);
    if (FT_Load_Glyph(ft_face, glyph_index, FT_LOAD_RENDER))
    {
        throw std::runtime_error("Failed to load glyph.");
    }

    GLuint texture = load_char_texture(glyph_index);
    return texture;
}

GLuint FontFT::load_char_texture(FT_UInt glyph_index)
{
    FT_Load_Glyph(ft_face, glyph_index, FT_LOAD_RENDER);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, ft_face->glyph->bitmap.width, ft_face->glyph->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE, ft_face->glyph->bitmap.buffer);
    return texture;
}
