#pragma once
#include "text_plan.hpp"

namespace ffx {
inline void announceGil(unsigned value) {
    TextPlan plan;prepareTextPlan(plan,"current-gil");
    plan.headline=planConcat(plan,planInteger(plan,value),planLiteral(plan,L" Gil"));
    commitTextPlan(plan);
}
}
