# Cardinality Estimation Engine

Experimental, AI-assisted learning prototype for the TUMuchData 2026 challenge. Not an official submission. Verify contest rules before submitting or publishing.

## Run
Python 3.10+; standard library only. Run `python -m unittest -v`.

## Approach
Exact marginal counts, budgeted complete pair histograms, Frechet intersection bounds, and distinct-group bounds. No independence assumption. Pair selection uses fixed column order; the budget counts entries, not bytes. Raw rows are used in training but not retained.

For predicate sets A and B in N rows, max(0, |A|+|B|-N) <= |A intersect B| <= min(|A|,|B|). For k predicates the lower bound is max(0, sum(counts)-(k-1)N). An exact pair intersection can replace two sets, tightening the same formula. Group lower bounds follow by dividing the qualifying-row lower bound by the maximum possible group size, rounding up. Group upper bounds follow from the row upper bound and the number of possible distinct tuples.

## Limitations
Equality predicates with hashable non-null values only; SQL NULL semantics, ranges, official serialization, byte limits, and scoring are not implemented. Marginal statistics are not budgeted. Pair selection is not adaptive yet. No claim of leaderboard performance.
