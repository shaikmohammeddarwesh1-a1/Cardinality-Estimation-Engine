"""Experimental equality-filter and GROUP BY cardinality bounds."""
from collections import Counter
from itertools import combinations


class Estimator:
    def __init__(self, rows, columns, max_pair_entries=10000):
        # Materialize training rows temporarily; never retain raw rows in the model.
        rows = list(rows)
        self.n = len(rows)
        self.columns = tuple(columns)
        # Exact marginal frequencies provide single-filter cardinalities.
        self.freq = {c: Counter(r[c] for r in rows) for c in self.columns}
        self.pairs = {}
        # Keep complete joint histograms only when they fit the entry budget.
        # Never use a truncated histogram as if it were complete.
        remaining = max_pair_entries
        for a, b in combinations(self.columns, 2):
            counts = Counter()
            for r in rows:
                counts[r[a], r[b]] += 1
                if len(counts) > remaining:
                    break
            else:
                self.pairs[a, b] = counts
                remaining -= len(counts)

    def bounds(self, filters):
        # Each equality predicate defines a set of qualifying row IDs.
        if not filters:
            return self.n, self.n
        counts = {c: self.freq[c][v] for c, v in filters.items()}
        k = len(counts)
        # Frechet intersection bounds hold without independence assumptions.
        lo = max(0, sum(counts.values()) - (k - 1) * self.n)
        hi = min(counts.values())
        # A known pair intersection is itself a set. Replace two marginal
        # sets with this smaller exact set to tighten both bounds.
        for (a, b), hist in self.pairs.items():
            if a in filters and b in filters:
                joint = hist[filters[a], filters[b]]
                lo = max(lo, joint + sum(counts[c] for c in counts if c not in (a, b)) - (k - 2) * self.n)
                hi = min(hi, joint)
        return lo, hi

    def group_bounds(self, filters, group_columns):
        # Bound the number of distinct surviving tuples, not surviving rows.
        groups = tuple(dict.fromkeys(group_columns))
        if not groups:
            raise ValueError('At least one GROUP BY column is required')
        lo, hi = self.bounds(filters)
        if not hi:
            return 0, 0
        # Filtered grouping columns can contribute at most one distinct value.
        free = [c for c in groups if c not in filters]
        if not free:
            return int(lo > 0), 1
        # Every group contains at most the largest marginal bucket of any
        # free grouping column. This gives a guaranteed lower bound.
        capacity = min(max(self.freq[c].values()) for c in free)
        lower = (lo + capacity - 1) // capacity
        upper = hi
        # Product of marginal distinct counts bounds distinct tuples.
        domain = 1
        for c in free:
            domain *= len(self.freq[c])
        upper = min(upper, domain)
        # For one free grouping column, remove impossible groups and derive
        # per-group bounds from the same intersection algorithm.
        if len(free) == 1:
            c = free[0]
            intervals = [self.bounds({**filters, c: v}) for v in self.freq[c]]
            lower = max(lower, sum(a > 0 for a, b in intervals))
            upper = min(upper, sum(b > 0 for a, b in intervals))
        return lower, upper
