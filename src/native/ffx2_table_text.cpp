// FFX-2 menu text captures; see ffx2_table_text.hpp.
#if FFX2_SUPPORT
#include "ffx2_table_text.hpp"
#include "ffx2_encoded_copy.hpp"
#include "ffx2_panel.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <algorithm>
#include <cstring>

namespace ffx {
namespace ffx2menu {
namespace {
std::uint32_t dword(const std::uint8_t* b,std::size_t at) {
    return b[at]|(std::uint32_t{b[at+1]}<<8)|(std::uint32_t{b[at+2]}<<16)|(std::uint32_t{b[at+3]}<<24);
}
}

bool findTextRange(const std::uint8_t* header,std::size_t size,unsigned id,TextRange& result,unsigned minimumStride) {
    result={};
    if(!header || size<0xc) return false;
    const auto count=dword(header,0);
    if(!count || count>MaxTextRanges || size<0xc+std::size_t{count}*20) return false;
    id&=0xfff;
    for(std::uint32_t i=0;i<count;++i) {
        const auto* range=header+0xc+i*20;
        const TextRange candidate{dword(range,0),dword(range,4),dword(range,8),dword(range,12),dword(range,16)};
        if(id<candidate.first || id>candidate.last) continue;
        if(candidate.stride<minimumStride || candidate.stride>MaxTextStride) return false;
        result=candidate;return true;
    }
    return false;
}

bool textRecordOffset(const TextRange& range,unsigned id,std::uint32_t& record,unsigned minimumStride) {
    id&=0xfff;
    if(id<range.first || id>range.last || range.stride<minimumStride) return false;
    const std::uint64_t at=std::uint64_t{range.records}+std::uint64_t{id-range.first}*range.stride;
    if(at>0x100000) return false;
    record=static_cast<std::uint32_t>(at);return true;
}
}

namespace {
uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}

// Validate the loaded range before reading `requiredBytes` of the record.
bool tableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,uintptr_t& record,uintptr_t& strings,
                 unsigned minimumStride=ffx2menu::MinTextStride) {
    if(!table || table>UINTPTR_MAX-ffx2menu::TextHeaderBytes) return false;
    std::uint8_t header[ffx2menu::TextHeaderBytes]{};
    if(!copy(table,header,0xc)) return false;
    std::uint32_t count=0;std::memcpy(&count,header,sizeof count);
    if(!count || count>ffx2menu::MaxTextRanges || !copy(table+0xc,header+0xc,count*20)) return false;
    ffx2menu::TextRange range;std::uint32_t offset=0;
    if(!ffx2menu::findTextRange(header,0xc+count*20,id,range,minimumStride) ||
       !ffx2menu::textRecordOffset(range,id,offset,minimumStride) || requiredBytes>range.stride) return false;
    if(minimumStride==2 && (range.last>0xfff || range.records<0xc+count*20 ||
        (range.last-range.first+1)*range.stride>range.strings)) return false;
    const auto end=std::uint64_t{table}+range.records+range.strings;
    if(end>UINTPTR_MAX || std::uint64_t{table}+offset+requiredBytes>end) return false;
    record=table+offset;strings=static_cast<uintptr_t>(end);return true;
}
}

bool ffx2TableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,uintptr_t& record,uintptr_t& strings) {
    record=0;strings=0;
    return tableRecord(table,id,requiredBytes,record,strings);
}

unsigned captureFfx2Charset(std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes) {
    const auto source=read<uintptr_t>(ffx2Address(Ffx2Only::Charset),0);
    return source && copy(source,bytes.data(),bytes.size())?static_cast<unsigned>(bytes.size()):0;
}

bool Ffx2GuardedReader::operator()(unsigned offset,std::uint8_t& value) {
    if(offset>=capacity) return false;
    if(offset<start || offset-start>=length) {
        constexpr unsigned PageBytes=0x1000;
        const auto at=source+offset;
        const auto bytes=(std::min)(PageBytes-static_cast<unsigned>(at&(PageBytes-1)),capacity-offset);
        length=0;
        if(!copy(at,chunk.data(),bytes)) return copy(at,&value,1);
        start=offset;length=bytes;
    }
    value=chunk[offset-start];
    return true;
}

unsigned captureFfx2FieldCharset(std::uint8_t* bytes,unsigned capacity) {
    const auto source=read<uintptr_t>(ffx2Address(Ffx2Only::Charset),0);
    if(!source || !bytes || source>UINTPTR_MAX-capacity) return 0;
    Ffx2GuardedReader reader(source,capacity);
    for(unsigned at=0;at<capacity;++at) {
        if(!reader(at,bytes[at])) return 0;
        if(!bytes[at]) return at+1;
    }
    return 0;
}

unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity,unsigned& valueSlots) {
    valueSlots=0;
    if(!source || !bytes || source>UINTPTR_MAX-capacity) return 0;
    Ffx2GuardedReader reader(source,capacity);
    return ffx2copy::copyEncoded(bytes,capacity,ffx2copy::End::String,reader,
        [&valueSlots](std::uint8_t code,std::uint8_t parameter,std::uint8_t*,unsigned) {
            if(code==0x12 && parameter>=0x30 && parameter<=0x32) valueSlots|=1u<<(parameter-0x30);
            return ffx2copy::KeepToken;
        });
}
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity) {
    unsigned valueSlots=0;
    return captureFfx2Encoded(source,bytes,capacity,valueSlots);
}

unsigned captureFfx2CharacterName(unsigned index,std::uint8_t* out,unsigned capacity) {
    constexpr unsigned RecordBytes=40;
    if(index>0x16) return 0;
    const auto selection=read<std::int32_t>(address(0)+ffx2Rva(Ffx2Only::NameTableIndex),-1);
    if(selection<0 || selection>16) return 0;
    uintptr_t names=selection?read<std::uint32_t>(address(0)+ffx2Rva(Ffx2Only::NameTables)+(selection-1)/2*4,0):0;
    if(!names) names=address(0)+ffx2Rva(Ffx2Only::CharacterNames);
    if(names>UINTPTR_MAX-index*RecordBytes) return 0;
    return captureFfx2Encoded(names+index*RecordBytes,out,std::min(capacity,RecordBytes));
}

uintptr_t ffx2MenuTextTable(unsigned space) {
    constexpr unsigned SpaceEntryBytes=12;
    const auto entry=ffx2Address(Ffx2Only::MenuTextSpaces)+space*SpaceEntryBytes;
    if(read<std::uint8_t>(entry,1)!=0) return 0;
    return read<uintptr_t>(entry+8,0);
}

namespace {
unsigned captureTableField(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity,bool shortLabel) {
    uintptr_t record=0,strings=0;
    std::uint8_t fields[ffx2menu::MinTextStride]{};
    const unsigned size=shortLabel?2u:static_cast<unsigned>(sizeof fields);
    if(!tableRecord(table,id,size,record,strings,shortLabel?2u:ffx2menu::MinTextStride) ||
       !copy(record,fields,size)) return 0;
    const unsigned offset=fields[field]|(unsigned{fields[field+1]}<<8);
    if(strings>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(strings+offset,out,capacity);
}

}
unsigned captureFfx2TableText(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity) {
    if(field!=ffx2menu::TextNameField && field!=ffx2menu::TextHelpField) return 0;
    return captureTableField(table,id,field,out,capacity,false);
}
unsigned captureFfx2ShortLabel(uintptr_t table,unsigned id,std::uint8_t* out,unsigned capacity) {
    return captureTableField(table,id,0,out,capacity,true);
}

namespace {
uintptr_t lmTable(unsigned index) {
    if(index>0x13) return 0;
    return read<uintptr_t>(ffx2Address(Ffx2Only::LmTables)+index*4);
}
}
unsigned captureFfx2LmText(std::uint16_t id,unsigned field,std::uint8_t* out,unsigned capacity) {
    const unsigned index=id>>12;
    const bool effect=index==5 || index==6 || index==7;
    if(index>10 || !(field==0 || (field==4 && (effect || index==0 || index==9)) ||
       (field==8 && (effect || index==2 || index==3)) || (index==3 && field==LmCommandHelp))) return 0;
    uintptr_t record=0,strings=0;
    std::uint16_t offset=0;
    if(!tableRecord(lmTable(index),id,field+2,record,strings,2) ||
       !copy(record+field,&offset,sizeof offset) || strings>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(strings+offset,out,capacity);
}
bool ffx2LmRecordWord(unsigned tableIndex,unsigned id,unsigned offset,std::uint16_t& value) {
    uintptr_t record=0,strings=0;
    return offset<=ffx2menu::MaxTextStride-2 && tableRecord(lmTable(tableIndex),id,offset+2,record,strings,2) &&
        copy(record+offset,&value,sizeof value);
}

uintptr_t ffx2KernelTextTable(unsigned id) {
    switch(id>>12) {
    case 2:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelItemText));
    case 3:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelAbilityText));
    case 4:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelMonsterCommandText));
    case 5:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelDressphereText));
    case 6:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelGridText));
    case 7:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelKeyItemText));
    case 8:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelAutoAbilityText));
    case 9:return read<uintptr_t>(ffx2Address(Ffx2Only::KernelAccessoryText));
    default:return 0;
    }
}
unsigned ffx2DressphereClassTextId(unsigned dress,unsigned character) {
    if(dress>=ffx2menu::DresspheresPerClass || character>=3) return ~0u;
    const auto remap=ffx2Address(Ffx2Only::DressphereTextRemap)+2*(3*dress+character);
    return read<std::uint16_t>(remap,0xffff)&0xfff;
}

// Placement refusal 0x1f3539: a nonzero signed word at block +4 + 32 * node.
// GridResources holds one layout resource per grid (0x1ecc70); +0x24 is the
// relative offset of the block pointer; the block starts with the node count.
bool ffx2GridNodeType(unsigned grid,unsigned node,std::int16_t& type) {
    if(grid>=ffx2menu::GridCount || node>=ffx2menu::GridNodeCount) return false;
    const auto resource=read<uintptr_t>(ffx2Address(Ffx2Only::GridResources)+4*grid);
    if(!resource || resource>UINTPTR_MAX-0x24) return false;
    const auto offset=read<std::uint32_t>(resource+0x24,0);
    if(!offset || offset>UINTPTR_MAX-resource) return false;
    const auto block=read<uintptr_t>(resource+offset);
    if(!block || block>UINTPTR_MAX-4-32*node-sizeof type) return false;
    const auto count=read<std::uint32_t>(block,0);
    if(count<1 || count>ffx2menu::GridNodeCount || node>=count) return false;
    return copy(block+4+32*node,&type,sizeof type);
}

// HD chooses the device at 0x10dc54, keyboard layout at 0x10cdd4, and
// controller action +14 at 0x10cbd1.
bool captureFfx2Icon(std::uint8_t token,ffx2text::FieldIconNames& icons) {
    if(token==ffx2text::DirectionIcon) {
        for(const auto direction:ffx2text::DirectionTokens) if(!captureFfx2Icon(direction,icons)) return false;
        return true;
    }
    const int action=ffx2text::fieldIconAction(token);
    if(action<0 || icons[action][0]) return true; // The decoder rejects unknown artwork.
    unsigned device=0;
    uint8_t layout=0;
    const auto config=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::InputConfig),0);
    if(!config || !copy(address(0)+ffx2Rva(Ffx2Only::IconDevice),&device,sizeof device) ||
       !copy(address(0)+ffx2Rva(Ffx2Only::BindingLayout),&layout,sizeof layout)) return false;
    const unsigned offset=(layout?0x2e8:0x1a4)+4*(action+(device?14:0));
    if(config>UINTPTR_MAX-offset) return false;
    const auto binding=read<unsigned>(config+offset,128);
    if(binding>=128) return false;
    const auto table=address(0)+ffx2Rva(device?Ffx2Only::PadNames:Ffx2Only::KeyNames);
    const auto source=read<uintptr_t>(table+4*binding,0);
    auto& label=icons[action];
    if(!source || source>UINTPTR_MAX-label.size()) return false;
    for(unsigned i=0;i<label.size();++i) {
        if(!copy(source+i,&label[i],1)) break;
        if(!label[i]) return label[0]!=0;
    }
    label.fill(0);
    return false;
}

void captureFfx2Icons(const std::uint8_t* text,unsigned length,ffx2text::FieldIconNames& icons) {
    // Walk the same control boundaries as encoded capture.
    std::array<std::uint8_t,256> scratch;
    if(!text || length>scratch.size()) return;
    ffx2copy::copyEncoded(scratch.data(),length,ffx2copy::End::String,
        [text](unsigned i,std::uint8_t& byte){byte=text[i];return true;},
        [&icons](std::uint8_t code,std::uint8_t parameter,std::uint8_t*,unsigned){
            if(code==0x0b) captureFfx2Icon(parameter,icons);
            return ffx2copy::KeepToken;
        });
}

bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out) {
    out={};
    return size==ffx2menu::EnglishCharsetBytes && std::find(bytes.begin(),bytes.end(),0)==bytes.end() &&
        ffx2text::parseCharset(bytes.data(),size,out) && out.glyphs.size()==ffx2menu::EnglishCharsetGlyphs;
}

namespace {
unsigned captureFfx2BankEntry(unsigned bankOffset,unsigned index,unsigned language,
    std::uint8_t* out,unsigned capacity) {
    const auto bank=read<uintptr_t>(ffx2Address(Ffx2Only::TextBanks),0);
    if(!bank || bank>UINTPTR_MAX-bankOffset) return 0;
    const auto table=read<uintptr_t>(bank+bankOffset,0);
    const unsigned first=table?read<std::uint16_t>(table,0):0;
    if(index>=first/4) return 0;
    const auto entryOffset=index*4+language*2;
    if(table>UINTPTR_MAX-entryOffset-sizeof(std::uint16_t)) return 0;
    const unsigned offset=read<std::uint16_t>(table+entryOffset,0);
    if(offset<first || table>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(table+offset,out,capacity);
}
}

unsigned captureFfx2BankText(unsigned bankOffset,unsigned index,std::uint8_t* out,unsigned capacity) {
    return captureFfx2BankEntry(bankOffset,index,0,out,capacity);
}

unsigned captureFfx2AreaText(unsigned area,std::uint8_t* out,unsigned capacity) {
    std::uint32_t flags=0;
    if(!copy(ffx2Address(Ffx2Only::FieldLanguageFlags),&flags,sizeof flags)) return 0;
    return captureFfx2BankEntry(0x2c,area,(flags>>3)&1u,out,capacity);
}
}
#endif
