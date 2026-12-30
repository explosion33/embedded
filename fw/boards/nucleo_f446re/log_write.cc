#include <cstdint>
#include <string_view>

#include "fw/boards/nucleo_f446re/board.h"
#include "fw/log/backend.h"

namespace fw::log::backend {

void Write(std::string_view text) { (void)fw::board::Console().Write(text); }

}  // namespace fw::log::backend
