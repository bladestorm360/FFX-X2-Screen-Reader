// FFX-2 Config submenu helpers; see ffx2_config.hpp.
#if FFX2_SUPPORT
#include "ffx2_config.hpp"
#include <utility>

namespace ffx::ffx2menu {
bool parseConfigRecord(int cursor,const std::uint8_t* record,std::size_t size,ConfigRecordSelection& result) {
    result={};
    if(!record || cursor<0 || cursor>=9 || size<16) return false;
    const auto at=[record](std::size_t offset){return record[offset]|(unsigned{record[offset+1]}<<8);};
    const unsigned count=at(4),value=at(12);
    if(!count || count>3 || value>=count) return false;
    result={static_cast<unsigned>(cursor),at(2),at(6+value*2),value,count};return true;
}

ConfigChange configChange(const ConfigRecordSelection& before,const ConfigRecordSelection& after) {
    if(before.index!=after.index) return ConfigChange::Row;
    if(before.labelId==after.labelId && before.valueIndex!=after.valueIndex) return ConfigChange::Value;
    return ConfigChange::None;
}

ConfigChange configTransition(bool readyBefore,unsigned phaseBefore,
    const ConfigRecordSelection& before,const ConfigRecordSelection& after) {
    if(readyBefore) return configChange(before,after);
    return phaseBefore==ConfigEntryPhase?ConfigChange::Row:ConfigChange::None;
}

ffx2text::MenuSpeech configSpeech(ConfigChange change,const std::string& labelUtf8,const std::string& valueUtf8,const std::string& helpUtf8) {
    const auto value=ffx2text::menuLine(valueUtf8);
    std::wstring heading;
    if(change==ConfigChange::Row) {
        heading=ffx2text::menuLine(labelUtf8);
        if(!heading.empty() && !value.empty()) heading+=L": ";
        heading+=value;
    } else if(change==ConfigChange::Value) heading=value;
    if(heading.empty()) return {};
    return {std::move(heading),ffx2text::menuLine(helpUtf8)};
}
}
#endif
