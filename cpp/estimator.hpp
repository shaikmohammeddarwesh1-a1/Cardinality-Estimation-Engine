#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cardinality {
using Count = std::int64_t;
using Value = std::int64_t;
using Row = std::vector<Value>;
using Filters = std::map<std::size_t, Value>;
struct Bounds { Count lower, upper; };

class Estimator {
    using Histogram = std::map<Value, Count>;
    using Joint = std::map<std::pair<Value, Value>, Count>;
    Count n_;
    std::vector<Histogram> marginal_;
    std::map<std::pair<std::size_t, std::size_t>, Joint> pairs_;

    // Missing values have exact frequency zero in a complete histogram.
    template<class Map, class Key>
    static Count lookup(const Map& histogram, const Key& key) {
        auto it = histogram.find(key);
        return it == histogram.end() ? 0 : it->second;
    }

    // Intersect two sets using only their cardinalities and universe size.
    // Subtraction-first formulation avoids overflow from adding counts.
    static Count intersectLower(Count a, Count b, Count n) {
        return std::max(Count{0}, a - (n - b));
    }

    // Saturate products at the known row bound to avoid overflow.
    static Count cappedProduct(Count a, Count b, Count cap) {
        if (!a || !b) return 0;
        return a > cap / b ? cap : a * b;
    }

public:
    Estimator(const std::vector<Row>& rows, std::size_t columns,
              std::size_t pairBudget = 10000)
        : n_(static_cast<Count>(rows.size())), marginal_(columns) {
        // Collect exact marginal frequencies; reject inconsistent row widths.
        for (const auto& row : rows) {
            if (row.size() != columns) throw std::invalid_argument("row width");
            for (std::size_t c = 0; c < columns; ++c) ++marginal_[c][row[c]];
        }

        // Prefer low-domain pairs: their full joint histograms are more
        // likely to fit the entry budget. This is a size heuristic, not
        // a measured query-workload or correlation ranking.
        std::vector<std::pair<std::size_t, std::size_t>> candidates;
        for (std::size_t a = 0; a < columns; ++a)
            for (std::size_t b = a + 1; b < columns; ++b)
                candidates.emplace_back(a, b);
        auto cost = [&](auto p) {
            return static_cast<long double>(marginal_[p.first].size())
                * marginal_[p.second].size();
        };
        std::stable_sort(candidates.begin(), candidates.end(),
                         [&](auto a, auto b) { return cost(a) < cost(b); });

        // Keep only complete joint histograms. A truncated histogram cannot
        // establish exact zero counts for unrecorded value combinations.
        for (auto [a, b] : candidates) {
            if (pairBudget == 0) break;
            Joint histogram;
            bool complete = true;
            for (const auto& row : rows) {
                ++histogram[{row[a], row[b]}];
                if (histogram.size() > pairBudget) { complete = false; break; }
            }
            if (complete) {
                pairBudget -= histogram.size();
                pairs_.emplace(std::make_pair(a, b), std::move(histogram));
            }
        }
    }

    Bounds estimate(const Filters& filters) const {
        // Each equality condition defines a subset of the original rows.
        Count lower = n_, upper = n_;
        std::map<std::size_t, Count> counts;
        for (auto [c, v] : filters) {
            Count count = lookup(marginal_.at(c), v);
            counts[c] = count;
            lower = intersectLower(lower, count, n_);
            upper = std::min(upper, count);
        }

        // Substitute exact joint counts for pairs of predicate sets.
        for (const auto& [key, histogram] : pairs_) {
            auto [a, b] = key;
            if (!counts.count(a) || !counts.count(b)) continue;
            Count joint = lookup(histogram, std::make_pair(filters.at(a), filters.at(b)));
            Count candidate = joint;
            for (auto [c, count] : counts)
                if (c != a && c != b) candidate = intersectLower(candidate, count, n_);
            lower = std::max(lower, candidate);
            upper = std::min(upper, joint);
        }
        return {lower, upper};
    }

    Bounds estimateGroups(const Filters& filters,
                          const std::vector<std::size_t>& groups) const {
        // GROUP BY counts distinct surviving tuples, not qualifying rows.
        if (groups.empty()) throw std::invalid_argument("empty grouping");
        std::set<std::size_t> free;
        for (auto c : groups) {
            marginal_.at(c);
            if (!filters.count(c)) free.insert(c);
        }
        auto [lo, hi] = estimate(filters);
        if (!hi) return {0, 0};
        if (free.empty()) return {lo > 0 ? 1 : 0, 1};

        // Every group is bounded by the largest bucket of each free column.
        Count capacity = n_, domain = 1;
        for (auto c : free) {
            Count largest = 0;
            for (auto [v, count] : marginal_[c]) largest = std::max(largest, count);
            capacity = std::min(capacity, largest);
            domain = cappedProduct(domain, static_cast<Count>(marginal_[c].size()), hi);
        }
        Count lower = lo / capacity + (lo % capacity != 0);
        Count upper = std::min(hi, domain);

        // For one grouping column, test whether each group is guaranteed,
        // possible, or impossible by adding its equality predicate.
        if (free.size() == 1) {
            auto c = *free.begin();
            Count guaranteed = 0, possible = 0;
            Filters query = filters;
            for (auto [v, count] : marginal_[c]) {
                query[c] = v;
                auto bound = estimate(query);
                guaranteed += bound.lower > 0;
                possible += bound.upper > 0;
            }
            lower = std::max(lower, guaranteed);
            upper = std::min(upper, possible);
        }
        return {lower, upper};
    }
};
} // namespace cardinality
