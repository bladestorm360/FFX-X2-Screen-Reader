// FFX-2 field dialogue decoder; see ffx2_dialogue_text.hpp.
#if defined(FFX2_SUPPORT) && FFX2_SUPPORT
#include "ffx2_dialogue_text.hpp"
#include <algorithm>
namespace ffx::ffx2text {
namespace {
void flatten(std::string& text) {
    std::string result;
    bool space=false;
    for(std::size_t at=0;at<text.size();++at) {
        const auto c=text[at];
        if(c==' ' || c=='\r' || c=='\n' || c=='\t') {space=!result.empty();continue;}
        // A dot leader pairs a label with its value, as on the Calm Lands
        // help pages. Read it as a colon; a three-dot ellipsis stays.
        const auto end=c=='.'?std::min(text.find_first_not_of('.',at),text.size()):at;
        if(end-at>=4) {result+=':';at=end-1;space=true;continue;}
        if(space) result+=' ';
        result+=c;space=false;
    }
    dropAbilityMarks(result);
    text=std::move(result);
}
}
FieldPage decodeFieldPage(const std::uint8_t* bytes,std::size_t length,const Charset& charset,const FieldTimes& times,const FieldIconNames& icons) {
    FieldPage page;
    if(!bytes || !length || length>4096) return page;
    int row=-1;
    bool rowToLineEnd=false;
    std::string line;
    struct Text {
        std::string& target;std::string& line;
        void operator+=(const std::string& more) {target+=more;line+=more;}
        void operator+=(const char* more) {target+=more;line+=more;}
        void operator+=(char more) {target+=more;line+=more;}
    };
    auto text=[&]() {return Text{row<0?page.prompt:page.choices[row],line};};
    auto endLine=[&]() {
        // A line of dashes draws a divider, as on the excavation results.
        // Keep its line slot so later rows keep their line numbers.
        if(line.size()>=3 && line.find('-')!=std::string::npos && line.find_first_not_of("- ")==std::string::npos) {
            auto& target=row<0?page.prompt:page.choices[row];
            if(target.size()>=line.size() && !target.compare(target.size()-line.size(),line.size(),line))
                target.erase(target.size()-line.size());
            line.clear();
        }
        flatten(line);page.lines.push_back(std::move(line));line.clear();
    };
    for(std::size_t at=0;at<length;) {
        const auto code=bytes[at++];
        if(code<=2) {
            flatten(page.prompt);
            for(auto& choice:page.choices) flatten(choice);
            endLine();
            page.valid=true;return page;
        }
        if(code==3) {
            text()+=' ';endLine();
            if(rowToLineEnd) {row=-1;rowToLineEnd=false;}
            continue;
        }
        if(code==5) continue;
        // The 39A7B0 control branch changes presentation, not text content.
        if(code==0x07 || code==0x09 || code==0x0a || code==0x0c || code==0x0e) {
            if(at==length) return {};
            // flatten() drops the space at the start of a line and merges doubles.
            if(code==0x07 && columnMove(bytes[at])) text()+=' ';
            ++at;continue;
        }
        if(code==0x0b) {
            if(at==length) return {};
            std::string name;
            if(!appendIconLabel(name,bytes[at++],icons)) return {};
            text()+=name;
            if(at<length && bytes[at]==0x0b) text()+=' ';
            continue;
        }
        if(code==0x10) {
            if(at==length) return {};
            const auto marker=bytes[at++];
            // Text that follows the end marker on the same line stays on the
            // row, as in the Lupine Dash "1: 1.49" entrant odds (nagi0000 217).
            rowToLineEnd=false;
            if(marker==0xff) {
                rowToLineEnd=row>=0 && at<length && bytes[at]>=0x2c;
                if(!rowToLineEnd) row=-1;
            }
            else if(marker>=0x30 && marker<0x30+ChoiceLimit) {
                row=marker-0x30;page.selector=true;page.choiceLines[row]=static_cast<unsigned>(page.lines.size());
            }
            else if(marker>=0x50 && marker<=0x56) page.numberDigits=marker-0x4f; // 0x39ae67
            else return {};
            continue;
        }
        if(code==0x12) {
            if(at==length) return {};
            const auto parameter=bytes[at++];
            if(parameter<0xe0 || parameter>0xef) return {};
            const bool global=parameter<0xe4;
            const auto digits=formatFieldTime(global?times.global:times.slot,parameter-(global?0xe0:0xe4));
            if(digits.empty()) return {};
            for(const auto glyph:digits) {
                const unsigned index=glyph-0x30;
                if(index>=charset.glyphs.size()) return {};
                text()+=charset.glyphs[index];
            }
            continue;
        }
        unsigned index=0;
        if(code>=0x30) index=code-0x30;
        else if(code>=0x2c) {
            if(at==length || bytes[at]<0x30) return {};
            index=(code-0x2b)*0xd0+bytes[at++]-0x30;
        } else return {}; // Unresolved names, values, button glyphs and language escapes.
        if(index>=charset.glyphs.size()) return {};
        text()+=charset.glyphs[index];
    }
    return {}; // A bounded prefix is not a complete current page.
}
// Getter 0x399fd0 subtracts 0x30 from the parameter and dispatches on the
// token through VA 0x79a524. Banks are offsets in [0x12d6200] (language 0).
FieldMacro fieldMacro(std::uint8_t code,std::uint8_t parameter) {
    if(parameter<0x30) return {};
    const unsigned p=parameter-0x30u;
    switch(code) {
    case 0x13: return p<=0x16?FieldMacro{MacroSource::Character,0,p}:FieldMacro{}; // 0x20c470
    case 0x16: return {MacroSource::Item,0,p};                                      // 0x21de70
    case 0x17: return {MacroSource::Accessory,0,p};                                 // 0x21de50
    case 0x19: case 0x1a: case 0x1b: return {MacroSource::Bank,code*4u-0x4cu,p};
    case 0x24: return {MacroSource::Bank,0x18,p+0xcf};
    case 0x1c: case 0x1d: return {MacroSource::Bank,0x24,(code-0x1cu)*0xd0+p};
    case 0x1e: case 0x1f: return {MacroSource::Bank,0x2c,(code-0x1eu)*0xd0+p};
    case 0x20: case 0x21: return {MacroSource::Bank,0x34,(code-0x20u)*0xd0+p};
    // 12: parameters below 0x50 index the slot's value records; 0xe0..0xef
    // format other values (0x395d00, 0x395ce0); the rest index button text.
    case 0x12:
        if(parameter<0x50) return {MacroSource::Value,0,p};
        if(parameter<0xe0 || parameter>=0xf0) return {MacroSource::Button,0,parameter-0x50u};
        return {};
    default: return {};
    }
}
bool validFieldTime(FieldTime value) {
    return value.seconds>=0 && value.final>=0;
}
std::vector<std::uint8_t> formatFieldTime(FieldTime value,unsigned selector) {
    if(!validFieldTime(value) || selector>11) return {};
    std::vector<std::uint8_t> out;
    const auto append=[&](std::int32_t part) {
        std::uint8_t digits[10];
        const auto count=fieldValueDigits(part,digits,sizeof digits);
        if(count==1) out.push_back(0x30);
        out.insert(out.end(),digits,digits+count);
    };
    const auto seconds=value.seconds;
    if(selector>=2) {append(seconds/60);out.push_back(0x4a);}
    if(selector>=1) {append(seconds%60);out.push_back(0x4a);}
    append(value.final);
    return out;
}
FieldMacro fieldValueMacro(std::uint8_t type,std::uint32_t value) {
    if(type==0x33) return {MacroSource::Item,0,value&0xfffu};
    if(type==0x36) return {MacroSource::AutoAbility,0,value&0xfffu};
    if(type<0x13 || type>0x23) return {};
    if(value/208u>0x24u-type) return {};
    const auto id=value;
    const auto token=static_cast<std::uint8_t>(type+id/208u);
    const auto parameter=static_cast<std::uint8_t>(0x30u+id%208u);
    return fieldMacro(token,parameter);
}
ValueKind fieldValueKind(std::uint8_t type) {
    if(!type) return ValueKind::Text;
    if(type==1 || type==2 || (type>=0x2b && type<=0x32)) return ValueKind::Number;
    return ValueKind::None; // 0xff shows a placeholder; other types are lookups.
}
unsigned fieldValueDigits(std::int32_t value,std::uint8_t* out,unsigned capacity) {
    std::uint8_t digits[10];unsigned count=0;
    auto rest=value<0?0u:static_cast<std::uint32_t>(value);
    do {digits[count++]=static_cast<std::uint8_t>(0x30+rest%10);rest/=10;} while(rest);
    if(!out || count>capacity) return 0;
    for(unsigned i=0;i<count;++i) out[i]=digits[count-1-i];
    return count;
}
std::wstring numberText(std::uint32_t value,unsigned digits) {
    if(!digits || digits>NumberDigitLimit) return {};
    std::wstring text(digits,L'0');
    for(unsigned i=digits;i--;value/=10) text[i]=static_cast<wchar_t>(L'0'+value%10);
    return text;
}
std::wstring numberDigit(std::uint32_t value,unsigned digits,unsigned cursor) {
    const auto text=numberText(value,digits);
    return cursor<text.size()?text.substr(cursor,1):std::wstring{};
}
}
#endif
