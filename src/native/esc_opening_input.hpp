#pragma once
#include <utility>

namespace ffx {
// Native input owner only. The opening can precede the adapter's first report
// of the same physical Escape press. A release or a close retires that claim.
struct EscOpeningInput {
    bool observedDown=false,pending=false;
    void opened(bool physicallyDown) {pending=physicallyDown && !observedDown;}
    void closed() {pending=false;}
    void released() {observedDown=pending=false;}
    bool pressed() {observedDown=true;return std::exchange(pending,false);}
};
inline EscOpeningInput escOpeningInput;
}
