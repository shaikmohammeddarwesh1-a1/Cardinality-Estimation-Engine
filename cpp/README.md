# C++17 prototype

Build and run from the repository root:

```sh
g++ -std=c++17 -O2 -Wall -Wextra cpp/test.cpp -o cardinality_test
./cardinality_test
```

On Windows PowerShell, use `./cardinality_test.exe` after compiling to that filename.

The header provides an Estimator class with estimate(filters) and estimateGroups(filters, groupingColumns). Columns are zero-indexed and values are signed 64-bit integers. Rows are only used during training. Bounds use exact marginals and complete budgeted joint histograms; no independence assumption is needed. Candidate pairs are ordered by marginal domain product, a size heuristic.

The test harness is designed to perform 300,000 randomized row/group interval checks against exact scans. Do not compile tests with NDEBUG.

Limitations: this is an AI-assisted experimental prototype, not the official submission. Equality predicates only; no SQL NULL semantics, range filters, official interface, serialization or strict byte-budget compliance. The pair budget counts histogram entries and excludes marginal and container overhead. Training may require O(N*C^2) pair scanning and ordered map operations. Official contest rules and leaderboard performance are unverified.
