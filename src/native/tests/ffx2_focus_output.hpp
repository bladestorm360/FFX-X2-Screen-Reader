#pragma once
#include "../speech_domains.hpp"

// The reader fixtures intercept the queue boundary. runtime_tests exercises
// delivery through the real repeat slot, preparation worker and fake backend.
namespace ffx::speechq {
std::wstring repeatLine;
bool emitOwned(std::wstring text,const Header& header,const char* producer,bool voiced,bool interrupt,
               const std::wstring& repeatText) {
    repeatLine=repeatText;
    return emitOwned(std::move(text),header,producer,voiced,interrupt);
}
}
