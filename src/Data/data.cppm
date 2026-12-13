module;

#include <cstddef>
#include <string>
#include <vector>

export module zl69.data;

import zl69.config;
import zl69.show;

export namespace zl69::data {

using zl69::config::Word;

struct CalcRecord {
    std::string expression;
    Word result{};
};

struct History {
    std::vector<CalcRecord> entries;

    void record(const std::string& expr, Word res) {
        entries.push_back(CalcRecord{expr, res});
    }

    void clear() {
        entries.clear();
    }

    bool empty() const {
        return entries.empty();
    }

    std::size_t size() const {
        return entries.size();
    }

    const CalcRecord& at(std::size_t idx) const {
        return entries.at(idx);
    }
};

} // namespace zl69::data

template <>
struct zl69::show::ShowTraits<zl69::data::CalcRecord> {
    static std::string show(const zl69::data::CalcRecord& rec) {
        return rec.expression + " => " + zl69::show::show(rec.result);
    }
};

template <>
struct zl69::show::ShowTraits<zl69::data::History> {
    static std::string show(const zl69::data::History& hist) {
        std::string out = "[";
        for (std::size_t i = 0; i < hist.entries.size(); ++i) {
            if (i > 0) {
                out += ", ";
            }
            out += zl69::show::show(hist.entries[i]);
        }
        out += "]";
        return out;
    }
};
