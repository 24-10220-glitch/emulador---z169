module;

#include <cmath>
#include <stdexcept>

export module zl69.math;

import zl69.config;

export namespace zl69::math {

using zl69::config::Word;

inline Word add(Word a, Word b) {
    return a + b;
}

inline Word sub(Word a, Word b) {
    return a - b;
}

inline Word mul(Word a, Word b) {
    return a * b;
}

inline Word div(Word a, Word b) {
    if (b == 0.0) {
        throw std::runtime_error("Error matematico: division entre cero");
    }
    return a / b;
}

inline bool is_zero(Word x) {
    return x == 0.0;
}

inline Word abs_val(Word x) {
    return std::fabs(x);
}

} // namespace zl69::math