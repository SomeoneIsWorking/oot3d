#ifndef _Z3DMESSAGE_H_
#define _Z3DMESSAGE_H_

// Message text is UTF-8 with control codes: 0x7F, then the code.
#define TEXT_CTRL_PREFIX 0x7F
#define TEXT_CTRL_WAIT_FOR_INPUT 0x01
#define TEXT_CTRL_INSTANT_TEXT_ON 0x04
#define TEXT_CTRL_INSTANT_TEXT_OFF 0x05

// Message_LayoutText hands each element to a text object through this table (vtable 0x4ECCD8).
typedef struct {
    /* 0x00 */ void* unk_00[5];
    /* 0x14 */ void* waitForInput; // box break
    /* 0x18 */ void* unk_18[2];
    /* 0x20 */ void* instantOn;    // MessageText_InstantOn
    /* 0x24 */ void* instantOff;   // MessageText_InstantOff
} MessageTextVtbl;

// A text element's button or icon: TEXT_CTRL_ICON, then the icon's number (docs/message.md).
#define TEXT_CTRL_NEW_LINE 0x1C
#define TEXT_CTRL_COLOR 0x1D
#define TEXT_CTRL_ICON 0x24
// A prompt icon (TEXT_CTRL_ICON's argument) is a 16 by 16 cell of rom:/message/parts.ctxb
// (256 by 128; docs/message.md "Prompt icons"): the face buttons and the shoulders along row 32.
#define MESSAGE_ICON_SHEET_WIDTH 256
#define MESSAGE_ICON_SHEET_HEIGHT 128
#define MESSAGE_ICON_CELL 16
#define MESSAGE_ICON_A 0x06 // to MESSAGE_ICON_R: A, B, X, Y, L, R from x 128, 16 apart, at y 32
#define MESSAGE_ICON_R 0x0B
#define MESSAGE_ICON_SERIES 100 // icon n plays the box's series 100 + n, which shows its sprite 100 + n
#define MESSAGE_BOX_SET_TEXT_FIND_SERIES 0x170 // MessageBox_SetText's bl QanFile_Find, for an icon's series
#define MESSAGE_ICON_BUTTONS_X 128
#define MESSAGE_ICON_BUTTONS_Y 32

// message/<language>/ltn16.qbf and message/sys8.qbf (docs/message.md, "The font files").
#define QBF_MAGIC 0x31464251 // "QBF1"

typedef struct {
    /* 0x00 */ u32 magic;
    /* 0x04 */ u16 glyphCount;
    /* 0x06 */ u16 cellCount;
    /* 0x08 */ u16 defaultChar; // drawn for a character the font lacks
    /* 0x0A */ u16 unk_0A;
    /* 0x0C */ u8 bitsPerPixel;
    /* 0x0D */ u8 cellWidth;
    /* 0x0E */ u8 cellHeight;
    /* 0x0F */ u8 format;       // 0 to 3: 4-bit alpha cells; 4: 8-bit
} QbfHeader; // size = 0x10

// Sorted by code; the cells follow the table.
typedef struct {
    /* 0x00 */ u16 code;
    /* 0x02 */ u16 cell;
    /* 0x04 */ u8 left;    // where the advance box starts in the cell
    /* 0x05 */ u8 advance;
    /* 0x06 */ u8 unk_06;
    /* 0x07 */ u8 unk_07;
} QbfGlyph; // size = 0x8

typedef struct {
    /* 0x00 */ u32 unk_00;
    /* 0x04 */ QbfHeader* data;
    /* 0x08 */ u32 size;
} QbfFont; // size = 0xC

// How a TextRenderer keeps glyphs in its texture (TextRenderer.glyphTextureMode).
#define GLYPH_TEXTURE_STATIC 1 // the font's characters 0 to 255, sixteen a row, filled once
#define GLYPH_TEXTURE_CACHE 2  // each character copied in as text first uses it (what the game uses)
#define GLYPH_TEXTURE_COLUMNS 16
#define GLYPH_TEXTURE_CHARS 256
// TextRenderer_AddGlyph's static branch: its call of QbfFont_GetDefaultChar for the cell of a
// character past GLYPH_TEXTURE_CHARS (the cell is the default character's), from its start.
#define TEXT_RENDERER_ADD_GLYPH_STATIC_CELL_CALL 0x160
// TextRenderer_FillStaticGlyphTexture's call of QbfFont_FindGlyph for each cell's character (the
// cell's number), from its start.
#define TEXT_RENDERER_FILL_STATIC_FIND_GLYPH_CALL 0x80

// Lays text out as quads over one glyph texture (docs/message.md, "Drawing glyphs").
typedef struct {
    /* 0x000 */ char unk_000[0x10];
    /* 0x010 */ QbfFont* font;
    /* 0x014 */ QbfFont* rubyFont;
    /* 0x018 */ u8 rubyOn;
    /* 0x019 */ u8 glyphTextureMode;
    /* 0x01A */ char unk_01A[0xDE];
    /* 0x0F8 */ void* cachedGlyphs; // 0x10 each: font, character, x, y in the texture
    /* 0x0FC */ u32 cachedGlyphCount;
    /* 0x100 */ char unk_100[0x9C];
    /* 0x19C */ s32 penX;
    /* 0x1A0 */ s32 penY;
    /* 0x1A4 */ char unk_1A4[0x4];
    /* 0x1A8 */ u32 quadCount;
    /* 0x1AC */ char unk_1AC[0x230];
    /* 0x3DC */ void* glyphTexture;
    /* 0x3E0 */ s32 glyphTextureWidth;
    /* 0x3E4 */ s32 glyphTextureHeight;
} TextRenderer;

// The message box's own sprites (docs/message.md, "The box's sprites"): the prompt icons a text
// names and the ocarina's staff are quads of its two sheets, each a Texture.
typedef struct MessageBox {
    /* 0x000 */ char unk_000[0x74];
    /* 0x074 */ char plateSheet[0x54];
    /* 0x0C8 */ char partsSheet[0x54]; // message/parts.ctxb
    /* 0x11C */ s32 iconCount;
    /* 0x120 */ char unk_120[0x04];
    /* 0x124 */ void* sprites[256]; // by message/sprite.qsp's numbers
    /* 0x524 */ void* elements[256]; // by message/layout.qly's: 100 the text's icons, 150 the staff's notes
} MessageBox;

// The sprite and the element of the box's text, and the element of the cursor beside its answers.
#define MESSAGE_BOX_TEXT 255
#define MESSAGE_BOX_CURSOR 3
#define MESSAGE_ELEMENT_SHOWN 0x6C // u8
// How many corners of a sprite's strip are drawn, and of its shadow's (s32): 6 a letter of the text
// but the last, 4 for it.
#define SPRITE_CORNERS 0x1C
#define SPRITE_SHADOW_CORNERS 0x1D4

// What makes the box's sprites: its class's third function, given a size.
#define MESSAGE_BOX_ALLOC 0x8
#define SPRITE_SIZE 0x394
#define MESSAGE_ICON_SERIES_SIZE 0xFC

// The series of an icon of one picture, all of them alike but for these (docs/message.md).
typedef struct MessageIconSeries {
    /* 0x00 */ char unk_00[0xBC];
    /* 0xBC */ f32 firstSpriteValue;
    /* 0xC0 */ s32 firstSprite;
    /* 0xC4 */ char unk_C4[0x08];
    /* 0xCC */ f32 lastSpriteValue;
    /* 0xD0 */ s32 lastSprite;
    /* 0xD4 */ char unk_D4[0x28];
} MessageIconSeries; // size = 0xFC

#endif //_Z3DMESSAGE_H_
