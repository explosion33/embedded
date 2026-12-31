#pragma once

#include <climits>
#include <cstddef>
#include <limits>

namespace lib {

// Generates a bit at position `bit` or 0 if `bit` exceeds the size of `T`.
template <typename T>
constexpr T GenerateBit(size_t bit) {
  if (bit < sizeof(T) * CHAR_BIT) {
    return T{1} << bit;
  }
  return 0;
}

// Generates a bit mask of `bit_width` 1s, or fills `T` with 1s, if the
// `bit_width` is too large.
template <typename T>
constexpr T GenerateBitMask(size_t bit_width) {
  if (bit_width < sizeof(T) * CHAR_BIT) {
    return GenerateBit<T>(bit_width) - 1;
  }

  return static_cast<T>(std::numeric_limits<__uint128_t>::max());
}

}  // namespace lib