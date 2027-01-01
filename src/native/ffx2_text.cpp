// FFX-2 text decoder; see ffx2_text.hpp.
#if defined(FFX2_SUPPORT) && FFX2_SUPPORT
#include "ffx2_text.hpp"
#include "ready_text.hpp"

namespace ffx::ffx2text {
std::wstring MenuSpeech::full() const {
    if(description.empty()) return headline;
    return headline+L". "+description;
}

namespace {
// Length of the well-formed UTF-8 sequence at data[0], or 0.
std::size_t sequenceLength(const std::uint8_t* data, std::size_t left) {
    const unsigned lead=data[0];
    std::size_t length=0; unsigned point=0, minimum=0;
    if(lead<0x80) return 1;
    if(lead>=0xc2 && lead<=0xdf) { length=2; point=lead&0x1f; minimum=0x80; }
    else if(lead>=0xe0 && lead<=0xef) { length=3; point=lead&0x0f; minimum=0x800; }
    else if(lead>=0xf0 && lead<=0xf4) { length=4; point=lead&0x07; minimum=0x10000; }
    else return 0;
    if(left<length) return 0;
    for(std::size_t i=1;i<length;++i) {
        if((data[i]&0xc0)!=0x80) return 0;
        point=(point<<6)|(data[i]&0x3f);
    }
    if(point<minimum || point>0x10ffff || (point>=0xd800 && point<=0xdfff)) return 0;
    return length;
}
void append(std::string& out, std::size_t index, const Charset& charset) {
    if(index<charset.glyphs.size()) out+=charset.glyphs[index];
}
}

std::wstring menuLine(const std::string& text,bool trimEdges) {
    auto line=decodeReadyAscii(reinterpret_cast<const std::uint8_t*>(text.data()),static_cast<unsigned>(text.size()));
    for(auto& c:line) if(c==L'\n' || c==L'\r') c=L' ';
    const auto first=line.find_first_not_of(L' ');
    if(first==std::wstring::npos) return {};
    return trimEdges?line.substr(first,line.find_last_not_of(L' ')-first+1):line;
}

bool parseCharset(const std::uint8_t* data, std::size_t size, Charset& out) {
    out.glyphs.clear();
    if(!data || !size) return false;
    std::vector<std::string> glyphs;
    for(std::size_t at=0;at<size;) {
        const auto length=sequenceLength(data+at,size-at);
        if(!length) return false;
        glyphs.emplace_back(reinterpret_cast<const char*>(data+at),length);
        at+=length;
    }
    out.glyphs=std::move(glyphs);
    return true;
}

bool parseLoadedCharset(const std::uint8_t* data, std::size_t capacity, Charset& out) {
    out.glyphs.clear();
    if(!data) return false;
    std::vector<std::string> glyphs;
    for(std::size_t at=0;at<capacity && data[at];) {
        const auto length=sequenceLength(data+at,capacity-at);
        if(!length) break; // uninitialised padding after the file
        glyphs.emplace_back(reinterpret_cast<const char*>(data+at),length);
        at+=length;
    }
    if(glyphs.size()<MinimumLoadedGlyphs) return false;
    out.glyphs=std::move(glyphs);
    return true;
}

int fieldIconAction(std::uint8_t icon) {
    constexpr std::uint8_t tokens[]={0x41,0x44,0x48,0x42,0x35,0x36,0x34,
                                     0x37,0x32,0x30,0x33,0x31,0x3b,0x38};
    for(unsigned i=0;i<sizeof tokens;++i) if(tokens[i]==icon) return static_cast<int>(i);
    return -1;
}

bool appendIconLabel(std::string& out,std::uint8_t icon,const FieldIconNames& icons) {
    const auto label=[&](std::uint8_t token)->const char* {
        const int action=fieldIconAction(token);
        if(action<0 || !icons[action].front() || icons[action].back()) return nullptr;
        return icons[action].data();
    };
    if(icon!=DirectionIcon) {
        const auto name=label(icon);
        if(name) out+=name;
        return name!=nullptr;
    }
    std::string joined;
    for(const auto token:DirectionTokens) {
        const auto name=label(token);
        if(!name) return false;
        if(!joined.empty()) joined+='/';
        joined+=name;
    }
    out+=joined;
    return true;
}

void dropAbilityMarks(std::string& text) {
    const auto mark=[](char c) {return c=='P' || c=='M' || c=='D' || c=='S' || c=='-';};
    const auto alnum=[](char c) {return (c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9');};
    std::string result;
    for(std::size_t at=0;at<text.size();++at) {
        if(text[at]=='(' && at+3<text.size() && mark(text[at+1]) && text[at+2]==')' && alnum(text[at+3])) {at+=2;continue;}
        result+=text[at];
    }
    text=std::move(result);
}

std::string decode(const std::uint8_t* source, std::size_t length, const Charset& charset,
                   const Values* values,const FieldIconNames* icons) {
    std::string out;
    if(!source) return out;
    for(std::size_t at=0;at<length;) {
        const unsigned byte=source[at];
        if(byte==0x00) break;
        if(byte>=0x30) { append(out,byte-0x30,charset); at+=1; continue; }
        if(byte==0x03) { out+='\n'; at+=1; continue; }
        if(byte==0x01 || byte==0x02 || byte==0x05) { at+=1; continue; }
        if(byte==0x12 && values) {
            if(at+1>=length) return {};
            const unsigned index=source[at+1]-0x30u;
            if(index>=values->size() || (*values)[index].empty()) return {};
            out+=(*values)[index]; at+=2; continue;
        }
        if(byte==0x0b && at+1<length && icons) {
            if(source[at+1]==0x89) out+="Lv.2";
            else appendIconLabel(out,source[at+1],*icons);
            at+=2;continue;
        }
        if(byte==0x07 && at+1<length) {
            if(columnMove(source[at+1]) && !out.empty() && out.back()!=' ' && out.back()!='\n') out+=' ';
            at+=2;continue;
        }
        if(byte==0x04) {
            // Japanese-table escape: three bytes when the next byte is a page byte.
            at+=(at+1<length && source[at+1]<=0x2f) ? 3 : 2; continue;
        }
        if(byte>=0x2c) {
            if(at+1>=length) break;
            const unsigned next=source[at+1];
            if(next>=0x30) append(out,(byte-0x2b)*0xd0+(next-0x30),charset);
            at+=2; continue;
        }
        at+=2; // 0x06..0x2b: control with one parameter byte
    }
    return out;
}
}
#endif
