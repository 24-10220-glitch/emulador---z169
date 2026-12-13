module;

#include <cmath>
#include <concepts>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

export module zl69.show;

import zl69.config;
import zl69.opcodes;
import zl69.machine;

export namespace zl69::show {

template <typename T>
struct ShowTraits;

template <typename T>
concept Show = requires(const T& x) {
    { ShowTraits<T>::show(x) } -> std::convertible_to<std::string>;
};

template <Show T>
inline std::string show(const T& x) {
    return ShowTraits<T>::show(x);
}

template <>
struct ShowTraits<bool> {
    static std::string show(bool b) {
        return b ? "true" : "false";
    }
};

template <>
struct ShowTraits<int> {
    static std::string show(int x) {
        return std::to_string(x);
    }
};

template <>
struct ShowTraits<double> {
    static std::string show(double x) {
        if (std::isnan(x)) return "NaN";
        if (std::isinf(x)) return (x > 0.0) ? "+Inf" : "-Inf";
        std::ostringstream oss;
        oss << std::setprecision(10) << x;
        return oss.str();
    }
};

template <>
struct ShowTraits<std::string> {
    static std::string show(const std::string& s) {
        return "\"" + s + "\"";
    }
};

template <>
struct ShowTraits<zl69::opcodes::OpCode> {
    static std::string show(zl69::opcodes::OpCode op) {
        return zl69::opcodes::to_string(op);
    }
};

template <Show T>
struct ShowTraits<std::vector<T>> {
    static std::string show(const std::vector<T>& xs) {
        std::string out = "<";
        for (std::size_t i = 0; i < xs.size(); ++i) {
            if (i > 0) out += ", ";
            out += zl69::show::show(xs[i]);
        }
        out += ">";
        return out;
    }
};

template <>
struct ShowTraits<zl69::machine::Machine> {
    static std::string show(const zl69::machine::Machine& m) {
        std::ostringstream oss;
        oss << "PC=" << m.pc
            << " | SP=" << m.sp
            << " | CSP=" << m.csp
            << " | HALT=" << (m.halted ? "1" : "0") << "\n";

        oss << "Stack: [";
        for (int i = 0; i <= m.sp; ++i) {
            if (i > 0) oss << ", ";
            oss << zl69::show::show(m.stack[static_cast<std::size_t>(i)]);
        }
        oss << "]\n";

        if (!m.last_error.empty()) {
            oss << "Error: " << m.last_error << "\n";
        }
        return oss.str();
    }
};

template <Show T>
inline void print_all(const std::vector<T>& items) {
    for (const auto& item : items) {
        std::cout << zl69::show::show(item) << '\n';
    }
}

} // namespace zl69::show
