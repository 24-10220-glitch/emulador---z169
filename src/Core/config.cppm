module;

#include <cstddef>
#include <cstdint>

export module zl69.config;

export namespace zl69::config {

using Byte = std::uint8_t;
using Word = double;
using Addr = std::uint16_t;

inline constexpr std::size_t MEMORY_SIZE     = 4096;
inline constexpr std::size_t DATA_STACK_SIZE = 256;
inline constexpr std::size_t CTRL_STACK_SIZE = 64;
inline constexpr std::size_t NUM_REGISTERS   = 32; // R00..R1F

} // namespace zl69::config
