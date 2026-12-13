import random
import unittest
from itertools import combinations, product
from estimator import Estimator


class BoundsTest(unittest.TestCase):
    def test_randomized_guarantees(self):
        # Fixed seed makes every run reproducible.
        rng = random.Random(42)
        cols = ('a', 'b', 'c')
        for _ in range(60):
            rows = [dict(zip(cols, (rng.randrange(3) for _ in cols))) for _ in range(rng.randrange(30))]
            for budget in (0, 5, 100):
                model = Estimator(rows, cols, budget)
                # Exhaustively enumerate equality filters, including absent values.
                for k in range(4):
                    for keys in combinations(cols, k):
                        for values in product(range(4), repeat=k):
                            f = dict(zip(keys, values))
                            matched = [r for r in rows if all(r[c] == v for c, v in f.items())]
                            lo, hi = model.bounds(f)
                            self.assertTrue(lo <= len(matched) <= hi)
                            # Compare group bounds with exact tuple counts.
                            for g in [('a',), ('b', 'c'), cols]:
                                actual = len({tuple(r[c] for c in g) for r in matched})
                                lo, hi = model.group_bounds(f, g)
                                self.assertTrue(lo <= actual <= hi)

if __name__ == '__main__':
    unittest.main()
