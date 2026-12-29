// FFX-2 menu text captures; see ffx2_table_text.hpp.
#if FFX2_SUPPORT
#include "ffx2_table_text.hpp"
#include "ffx2_encoded_copy.hpp"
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

bool findTextRange(const std::uint8_t* header,std::size_t size,unsigned id,TextRange& result) {
    result={};
    if(!header || size<0xc) return false;
    const auto count=dword(header,0);
    if(!count || count>MaxTextRanges || size<0xc+std::size_t{count}*20) return false;
    id&=0xfff;
    for(std::uint32_t i=0;i<count;++i) {
        const auto* range=header+0xc+i*20;
        const TextRange candidate{dword(range,0),dword(range,4),dword(range,8),dword(range,12),dword(range,16)};
        if(id<candidate.first || id>candidate.last) continue;
        if(candidate.stride<MinTextStride || candidate.stride>MaxTextStride) return false;
        result=candidate;return true;
    }
    return false;
}

bool textRecordOffset(const TextRange& range,unsigned id,std::uint32_t& record) {
    id&=0xfff;
    if(id<range.first || id>range.last || range.stride<MinTextStride) return false;
    const std::uint64_t at=std::uint64_t{range.records}+std::uint64_t{id-range.first}*range.stride;
    if(at>0x100000) return false;
    record=static_cast<std::uint32_t>(at);return true;
}
}

namespace {
uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}

// Validate the loaded range before reading `requiredBytes` of the record.
bool tableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,uintptr_t& record,uintptr_t& strings) {
    if(!table || table>UINTPTR_MAX-ffx2menu::TextHeaderBytes) return false;
    std::uint8_t header[ffx2menu::TextHeaderBytes]{};
    if(!copy(table,header,0xc)) return false;
    std::uint32_t count=0;std::memcpy(&count,header,sizeof count);
    if(!count || count>ffx2menu::MaxTextRanges || !copy(table+0xc,header+0xc,count*20)) return false;
    ffx2menu::TextRange range;std::uint32_t offset=0;
    if(!ffx2menu::findTextRange(header,0xc+count*20,id,range) ||
       !ffx2menu::textRecordOffset(range,id,offset) || requiredBytes>range.stride) return false;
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

unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity,unsigned& valueSlots) {
    valueSlots=0;
    if(!source || !bytes || source>UINTPTR_MAX-capacity) return 0;
    return ffx2copy::copyEncoded(bytes,capacity,ffx2copy::End::String,
        [source](unsigned offset,std::uint8_t& value) {return copy(source+offset,&value,1);},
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

unsigned captureFfx2TableText(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity) {
    if(field!=ffx2menu::TextNameField && field!=ffx2menu::TextHelpField) return 0;
    uintptr_t record=0,strings=0;
    std::uint8_t fields[ffx2menu::MinTextStride]{};
    if(!tableRecord(table,id,sizeof fields,record,strings) || !copy(record,fields,sizeof fields)) return 0;
    const unsigned offset=fields[field]|(unsigned{fields[field+1]}<<8);
    if(strings>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(strings+offset,out,capacity);
}

bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out) {
    out={};
    return size==ffx2menu::EnglishCharsetBytes && std::find(bytes.begin(),bytes.end(),0)==bytes.end() &&
        ffx2text::parseCharset(bytes.data(),size,out) && out.glyphs.size()==ffx2menu::EnglishCharsetGlyphs;
}
}
#endif
