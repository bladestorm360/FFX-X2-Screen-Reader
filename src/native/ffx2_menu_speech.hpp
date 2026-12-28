#pragma once
#include "ffx2_text.hpp"
#include "settings.hpp"
#include "speech_domains.hpp"

namespace ffx::ffx2menu {
// Capture the preference at focus time, even if F7 changes before preparation.
template<class Snapshot>
bool captureFocus(unsigned domain,Snapshot& snapshot,unsigned epoch) {
    snapshot.automatic=setting(Setting::AutoDetail)!=0;
    return speechq::captureDomain(domain,snapshot,epoch);
}

// Preparation worker only. Keep the existing single interrupting line and
// let F11 repeat that complete line even when only the headline was spoken.
inline bool emitFocus(const ffx2text::MenuSpeech& speech,bool automatic,
                      const speechq::Header& header,const char* producer) {
    if(speech.headline.empty() || header.generation!=generation()) return false;
    if(automatic || speech.description.empty())
        return speechq::emitOwned(speech.full(),header,producer,false,true);
    return speechq::emitOwned(speech.headline,header,producer,false,true,speech.full());
}
}
