#include "estimator.hpp"
#include <cassert>
#include <iostream>
#include <random>
using namespace cardinality;

int main() {
    // Fixed random seed makes failures reproducible.
    std::mt19937 rng(42);
    std::size_t checks = 0;
    for (int trial = 0; trial < 100; ++trial) {
        std::vector<Row> rows(rng() % 40, Row(3));
        for (auto& row : rows)
            for (auto& v : row) v = rng() % 3;

        // Exercise marginal-only, partial-pair and complete-pair models.
        for (std::size_t budget : {0, 5, 100}) {
            Estimator model(rows, 3, budget);
            // Each digit selects no predicate or an equality value 0..3.
            for (int code = 0; code < 125; ++code) {
                Filters filters;
                int digits = code;
                for (std::size_t c = 0; c < 3; ++c, digits /= 5)
                    if (digits % 5) filters[c] = digits % 5 - 1;

                // Compute exact results by scanning the original table.
                std::vector<Row> matched;
                for (const auto& row : rows) {
                    bool valid = true;
                    for (auto [c, v] : filters) valid &= row[c] == v;
                    if (valid) matched.push_back(row);
                }
                auto b = model.estimate(filters);
                assert(b.lower <= static_cast<Count>(matched.size()));
                assert(static_cast<Count>(matched.size()) <= b.upper);
                ++checks;

                // Check all seven nonempty grouping-column subsets.
                for (int mask = 1; mask < 8; ++mask) {
                    std::vector<std::size_t> groups;
                    for (std::size_t c = 0; c < 3; ++c)
                        if (mask & (1 << c)) groups.push_back(c);
                    std::set<Row> distinct;
                    for (const auto& row : matched) {
                        Row tuple;
                        for (auto c : groups) tuple.push_back(row[c]);
                        distinct.insert(tuple);
                    }
                    b = model.estimateGroups(filters, groups);
                    assert(b.lower <= static_cast<Count>(distinct.size()));
                    assert(static_cast<Count>(distinct.size()) <= b.upper);
                    ++checks;
                }
            }
        }
    }
    std::cout << checks << " bound checks passed\n";
}
