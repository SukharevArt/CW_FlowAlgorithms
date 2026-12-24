#ifndef PUSH_RELABEL_FIXED_H
#define PUSH_RELABEL_FIXED_H

#include "push_relabel.h"

namespace max_flow {

// Preserve the public class and CSV label for the corrected FIFO implementation.
class PushRelabelFixed : public PushRelabel {
public:
    using PushRelabel::PushRelabel;
    std::string getName() const override { return "Push-Relabel (Fixed)"; }
};

} // namespace max_flow

#endif // PUSH_RELABEL_FIXED_H
