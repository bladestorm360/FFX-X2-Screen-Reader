#pragma once
#if FFX2_SUPPORT
#include "ffx2_table_text.hpp"
#include "ffx2_text.hpp"

namespace ffx {
struct LmText {
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<uint8_t,128> bytes{};
    unsigned size=0;
    bool capture(uint16_t id) {
        size=captureFfx2LmText(id,0,bytes.data(),static_cast<unsigned>(bytes.size()));
        if(!size || !captureFfx2Charset(charset)) {size=0;return false;}
        return true;
    }
    std::wstring decode() const {
        ffx2text::Charset glyphs;
        if(!size || size>bytes.size() || !parseFfx2Charset(charset,static_cast<unsigned>(charset.size()),glyphs)) return {};
        return ffx2text::menuLine(ffx2text::decode(bytes.data(),size,glyphs));
    }
};
}

#endif
