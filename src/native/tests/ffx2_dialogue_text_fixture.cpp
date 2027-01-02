// FFX-2 dialogue page decoder. Synthetic text only: no executable, archive,
// extracted charset or game script.
#include "../ffx2_dialogue_text.hpp"
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
int checks=0,failures=0;
void expect(bool value,const char* message) {
    ++checks;
    if(!value) {std::fprintf(stderr,"FAIL: %s\n",message);++failures;}
}
ffx::ffx2text::FieldPage page(std::initializer_list<std::uint8_t> source) {
    ffx::ffx2text::Charset charset;
    charset.glyphs.resize(0xd1,".");
    charset.glyphs[0]=" ";charset.glyphs[1]="A";charset.glyphs[2]="B";
    charset.glyphs[3]="\xc3\xa9";charset.glyphs[0xd0]="Z";charset.glyphs[0xfe-0x30]="-";
    const std::vector<std::uint8_t> bytes(source);
    return ffx::ffx2text::decodeFieldPage(bytes.data(),bytes.size(),charset);
}
}
int main() {
    auto p=page({0x30,0x31,0x03,0x32,0});
    expect(p.valid && p.prompt=="A B" && !p.selector,"current page joins visible lines and trims whitespace");
    for(const auto end:{0,1,2}) {
        p=page({0x31,static_cast<std::uint8_t>(end),0x32,0});
        expect(p.valid && p.prompt=="A","native page boundary never exposes the next page");
    }
    p=page({0x31,0x10,0x30,0x32,0x10,0x31,0x33,0x10,0xff,0});
    expect(p.valid && p.selector && p.prompt=="A" && p.choices[0]=="B" && p.choices[1]=="\xc3\xa9",
           "native 10 row markers separate prompt and UTF-8 choices");
    p=page({0x10,0x4f,0x31,0});
    expect(p.valid && p.choices[31]=="A","last supported choice row remains bounded");
    expect(!page({0x31,0x10,0x57,0x32,0}).valid,"invalid choice row refuses the whole page");
    p=page({0x31,0x10,0x53,0x32,0});
    expect(p.valid && p.prompt=="AB" && p.numberDigits==4 && !p.selector,"numeric entry marker keeps the prompt");
    p=page({0x2c,0x30,0});
    expect(p.valid && p.prompt=="Z","page-prefixed glyph uses the X-2 charset");
    expect(!page({0x2d,0x30,0}).valid,"missing charset glyph refuses incomplete speech");
    for(const auto code:{0x0b,0x12,0x13,0x19,0x2b})
        expect(!page({0x31,static_cast<std::uint8_t>(code),0x30,0x32,0}).valid,
               "unsupported button/name/value controls never become misleading partial speech");
    expect(!page({0x04,0x40,0}).valid,"unsupported Japanese escape is not silently erased");
    p=page({0x31,0x09,0,0x0c,0x40,0x0e,0x40,0x32,0});
    expect(p.valid && p.prompt=="AB","verified visual controls consume their parameter, including zero");
    p=page({0x31,0x07,0x00,0x0a,0xff,0x32,0});
    expect(p.valid && p.prompt=="AB","highlight and colour controls each skip exactly one operand, including zero and large values");
    p=page({0x10,0x30,0x31,0x07,0x54,0x32,0x30,0x07,0x54,0x31,0x03,0x10,0x31,0x07,0x54,0x32,0});
    expect(p.valid && p.choices[0]=="A B A" && p.choices[1]=="B","column moves in YRP rows become single word breaks");
    p=page({0x07,0x31,0x31,0x03,0x32,0x07,0x32,0x31,0});
    expect(p.valid && p.prompt=="A B A","centred and right-aligned text is a separate word");
    p=page({0x31,0x03,0xfe,0xfe,0xfe,0x03,0x32,0});
    expect(p.valid && p.prompt=="A B" && p.lines.size()==3 && p.lines[1].empty(),"dash divider lines stay silent and keep their line");
    p=page({0x31,0x40,0x40,0x40,0x40,0x40,0x30,0x32,0x03,0x31,0x40,0x40,0x40,0x32,0});
    expect(p.valid && p.prompt=="A: B A...B","dot leaders read as a colon and an ellipsis stays");
    p=page({0x31,0x03,0x10,0x30,0x31,0x10,0xff,0x40,0x30,0x32,0x03,0x10,0x31,0x32,0x10,0xff,0x40,0x30,0x31,0});
    expect(p.valid && p.prompt=="A" && p.choices[0]=="A. B" && p.choices[1]=="B. A",
           "text after a row end marker stays on that row until the line ends");
    p=page({0x10,0x30,0x31,0x10,0xff,0x03,0x32,0});
    expect(p.valid && p.choices[0]=="A" && p.prompt=="B","a line after a closed row returns to the prompt");
    p=page({0x07,0x40,0x0a,0x48,0x0a,0x50,0x07,0xdc,0x0b,0x36,0});
    expect(!p.valid,"button icon remains unresolved without captured key labels");
    expect(!page({0x31,0x10}).valid && !page({0x31,0x2c}).valid,"truncated controls fail closed");
    expect(!page({0x31,0x07}).valid && !page({0x31,0x0a}).valid,"truncated highlight and colour controls fail closed");
    expect(!page({0x31}).valid,"unterminated input fails closed");
    expect(!ffx::ffx2text::decodeFieldPage(nullptr,4,{}).valid,"null input fails closed");
    expect(page({0}).valid && page({0}).prompt.empty(),"empty native page remains silent");
    // The Beyond riddle (dome0600 message 12) draws rows in order 0, 2, 3, 4, 1.
    p=page({0x10,0x30,0x31,0x03,0x10,0x32,0x32,0x03,0x10,0x33,0x33,0x03,0x10,0x34,0x31,0x32,0x03,0x10,0x31,0x32,0x31,0});
    expect(p.valid && p.choices[0]=="A" && p.choices[1]=="BA" && p.choices[2]=="B" && p.choices[3]=="\xc3\xa9" &&
           p.choices[4]=="AB" && p.choiceLines[1]==4,"out-of-order row markers keep each native row with its own text");
    // Shop selector shape: blank header lines, then one row marker per line.
    p=page({0x09,0x30,0x03,0x03,0x10,0x30,0x03,0x10,0x31,0x03,0x03,0x10,0x32,0x31,0});
    expect(p.valid && p.lines.size()==6 && p.choiceLines[0]==2 && p.choiceLines[1]==3 && p.choiceLines[2]==5,
           "choice markers record the line they start on");
    p=page({0x31,0x03,0x07,0x54,0x32,0x03,0x03,0x33,0});
    expect(p.valid && p.lines.size()==4 && p.lines[0]=="A" && p.lines[1]=="B" && p.lines[2].empty() && p.lines[3]=="\xc3\xa9",
           "each 03 line keeps its own text for column rows");
    using namespace ffx::ffx2text;
    // Two independently indented rows in a six-glyph synthetic alphabet.
    const std::uint8_t selector[]={3,7,0x42,0x10,0x30,0x30,0x31,0x32,
        3,7,0x46,0x10,0x31,0x33,0x34,0x35,7,0xd5,0};
    Charset choiceCharset;choiceCharset.glyphs={"R","e","d","S","k","y"};
    p=decodeFieldPage(selector,sizeof selector,choiceCharset);
    expect(p.valid && p.selector && p.choices[0]=="Red" && p.choices[1]=="Sky",
        "indent and row markers preserve two distinct choices");
    expect(numberText(125,4)==L"0125" && numberText(123456,3)==L"456","numbers show their digit count");
    expect(numberText(1,0).empty() && numberText(1,9).empty(),"digit count outside 1 to 8 is refused");
    expect(numberDigit(125,4,3)==L"5" && numberDigit(125,4,0)==L"0" && numberDigit(125,4,4).empty(),"focused digit");
    auto m=fieldMacro(0x13,0x46);
    expect(m.source==MacroSource::Character && m.index==0x16,"last character name");
    expect(fieldMacro(0x13,0x47).source==MacroSource::None,"character past 0x16 is refused");
    m=fieldMacro(0x16,0x35);expect(m.source==MacroSource::Item && m.index==5,"item name");
    m=fieldMacro(0x1a,0x30);expect(m.source==MacroSource::Bank && m.bankOffset==0x1c && m.index==0,"bank token 1a");
    m=fieldMacro(0x24,0x31);expect(m.source==MacroSource::Bank && m.bankOffset==0x18 && m.index==0xd0,"token 24 shares bank 18");
    m=fieldMacro(0x1d,0x30);expect(m.source==MacroSource::Bank && m.bankOffset==0x24 && m.index==0xd0,"token 1d pages by 0xd0");
    m=fieldMacro(0x21,0x31);expect(m.source==MacroSource::Bank && m.bankOffset==0x34 && m.index==0xd1,"token 21");
    m=fieldMacro(0x1f,0x30);expect(m.source==MacroSource::Bank && m.bankOffset==0x2c && m.index==0xd0,"token 1f");
    const auto accessory=fieldMacro(0x17,0xa2);
    expect(accessory.source==MacroSource::Accessory && accessory.index==0x72,"token 17 names an accessory, as in the Calm Lands prize list");
    for(const auto code:{0x11,0x14,0x15,0x18,0x22,0x23,0x25})
        expect(fieldMacro(static_cast<std::uint8_t>(code),0x30).source==MacroSource::None,"formatted or unknown tokens stay unresolved");
    expect(fieldMacro(0x16,0x2f).source==MacroSource::None,"parameter below 0x30 is refused");
    m=fieldMacro(0x12,0x4f);expect(m.source==MacroSource::Value && m.index==0x1f,"token 12 below 0x50 is a value record");
    m=fieldMacro(0x12,0x50);expect(m.source==MacroSource::Button && m.index==0,"token 12 from 0x50 is button text");
    m=fieldMacro(0x12,0xf5);expect(m.source==MacroSource::Button && m.index==0xa5,"token 12 from 0xf0 is button text");
    expect(fieldMacro(0x12,0xe0).source==MacroSource::None && fieldMacro(0x12,0xef).source==MacroSource::None,
        "token 12 0xe0 to 0xef time tokens use the separate clock snapshots");
    expect(fieldMacro(0x12,0x2f).source==MacroSource::None,"token 12 parameter below 0x30 is refused");
    expect(formatFieldTime({0,3},0)==std::vector<std::uint8_t>{'0','3'},"time selector zero emits final component only");
    expect(formatFieldTime({61,4},1)==std::vector<std::uint8_t>({'0','1',0x4a,'0','4'}),"selector one emits seconds remainder and final component");
    expect(formatFieldTime({3601,9},2)==std::vector<std::uint8_t>({'6','0',0x4a,'0','1',0x4a,'0','9'}),"selector two emits minutes, seconds and final component");
    expect(formatFieldTime({3601,9},11)==formatFieldTime({3601,9},2),"higher selectors keep the same three components");
    expect(formatFieldTime({-1,0},1).empty() && formatFieldTime({0,-1},1).empty(),"negative native time components are rejected");
    auto valueMacro=fieldValueMacro(0x33,0x80001005);
    expect(valueMacro.source==MacroSource::Item && valueMacro.index==5,"item value record uses low twelve-bit id");
    valueMacro=fieldValueMacro(0x36,5);
    expect(valueMacro.source==MacroSource::AutoAbility && valueMacro.index==5,"auto-ability record keeps its name-field id");
    expect(fieldValueMacro(0x16,0x1005).source==MacroSource::None,"normalized records never mask high bits");
    const auto bank=fieldValueMacro(0x1c,208);
    expect(bank.source==MacroSource::Bank && bank.index==208,"normalized record crosses a native token page");
    expect(fieldValueMacro(0x13,0xffffffff).source==MacroSource::None,"negative normalized value is refused");
    expect(fieldValueMacro(0x12,5).source==MacroSource::None,"value record type gate is enforced");
    expect(fieldValueKind(0)==ValueKind::Text && fieldValueKind(1)==ValueKind::Number && fieldValueKind(2)==ValueKind::Number &&
        fieldValueKind(0x2b)==ValueKind::Number && fieldValueKind(0x32)==ValueKind::Number,"value record text and number types");
    for(const auto type:{0x03,0x13,0x2a,0x33,0x38,0xff})
        expect(fieldValueKind(static_cast<std::uint8_t>(type))==ValueKind::None,"other value record types stay unresolved");
    std::uint8_t digits[12]{};
    expect(fieldValueDigits(1234,digits,sizeof digits)==4 && !std::memcmp(digits,"\x31\x32\x33\x34",4),"number digits use text codes");
    expect(fieldValueDigits(-7,digits,sizeof digits)==1 && digits[0]==0x30,"negative values clamp to 0");
    expect(fieldValueDigits(2147483647,digits,sizeof digits)==10,"largest value has ten digits");
    expect(fieldValueDigits(1234,digits,3)==0,"digits past capacity are refused");
    std::printf("FFX-2 dialogue text fixture: %d checks, %d failures.\n",checks,failures);
    return failures?1:0;
}
