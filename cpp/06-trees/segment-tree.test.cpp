#include "range-sum-contract.hpp"
#include "segment-tree.hpp"

#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// The whole shared suite runs first, then the cases about the thing that makes this a tree
// rather than a loop: that a query stops as soon as a node's range is fully inside the
// query's, instead of descending to the leaves.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up to
// that point. There is no memory management anywhere in this file -- the structure is one
// std::vector -- so a sanitizer build has nothing to find here, unlike the first half of
// the chapter.
int main() {
    try {
        contract::run<dsa::SegmentTree>("segment");

        {
            // The half-open convention's payoff, stated as a property rather than as an
            // example: [a,b) and [b,c) together are exactly [a,c), with no +1 anywhere and
            // nothing counted twice. A query whose overlap test uses < where it should use
            // <= double-counts the boundary element and fails here on every split.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> what(-100, 100);

            std::vector<int> model;
            for (int i = 0; i < 60; ++i) model.push_back(what(rng));
            dsa::SegmentTree sums(model);

            bool ok = true;
            for (std::size_t a = 0; a <= 60 && ok; ++a) {
                for (std::size_t b = a; b <= 60; ++b) {
                    for (std::size_t c = b; c <= 60; c += 7) {
                        if (sums.range_sum(a, c) != sums.range_sum(a, b) + sums.range_sum(b, c)) {
                            ok = false;
                        }
                    }
                }
            }
            check::is_true("segment: adjacent ranges chain without a gap", ok);
        }

        {
            // value_at is defined here as a one-element range, so the two must be the same
            // number by construction -- and this checks the definition survives updates,
            // which is where the recombination on the way back up gets exercised.
            std::vector<int> model(40, 0);
            dsa::SegmentTree sums(model);
            bool ok = true;

            for (std::size_t i = 0; i < 40 && ok; ++i) {
                model[i] = static_cast<int>(i) * 3;
                sums.update(i, model[i]);

                for (std::size_t j = 0; j < 40; ++j) {
                    if (sums.value_at(j) != model[j]) ok = false;
                    if (sums.range_sum(j, j + 1) != model[j]) ok = false;
                }
            }
            check::is_true("segment: single-point ranges agree with value_at", ok);
        }

        {
            // Not a timing assertion -- this suite has none -- but the case where the
            // difference shows. Twenty thousand queries over a hundred thousand elements is
            // about 350,000 node visits if the total-overlap shortcut is there, and two
            // billion if it is not: a query that recurses all the way to the leaves and
            // adds them up is completely correct and is a linear scan wearing a tree
            // costume.
            //
            // If this case is the slowest thing in the file by an order of magnitude, look
            // at sum_of's second case.
            const std::size_t n = 100000;
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> what(0, 99);
            std::uniform_int_distribution<std::size_t> where(0, n - 1);

            std::vector<int> model;
            model.reserve(n);
            long long total = 0;
            for (std::size_t i = 0; i < n; ++i) {
                model.push_back(what(rng));
                total += model.back();
            }

            dsa::SegmentTree sums(model);
            check::equal("segment: the total of a hundred thousand", sums.range_sum(0, n), total);

            bool ok = true;
            for (int step = 0; step < 20000 && ok; ++step) {
                const std::size_t left = where(rng);
                std::uniform_int_distribution<std::size_t> upper(left, n);
                const std::size_t right = upper(rng);

                // Checked against the two prefixes rather than a loop, so the case itself
                // stays O(1) per step and the only thing that can be slow is the structure.
                if (sums.range_sum(left, right) != sums.range_sum(0, right) - sums.range_sum(0, left)) {
                    ok = false;
                }
            }
            check::is_true("segment: queries on a large tree are not secretly linear", ok);
        }

        {
            // An update touches one root-to-leaf path, so the total has to move by exactly
            // the delta and by nothing else. An update_at that descends into both halves --
            // the easiest mistake, since build_from does exactly that -- writes a leaf that
            // does not belong to the index, and this drifts immediately.
            const std::size_t n = 50000;
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> what(-1000, 1000);
            std::uniform_int_distribution<std::size_t> where(0, n - 1);

            std::vector<int> model(n, 0);
            dsa::SegmentTree sums(model);
            long long total = 0;
            bool ok = true;

            for (int step = 0; step < 20000 && ok; ++step) {
                const std::size_t index = where(rng);
                const int value = what(rng);

                total += value - model[index];
                model[index] = value;
                sums.update(index, value);

                if (sums.range_sum(0, n) != total) ok = false;
            }
            check::is_true("segment: updates on a large tree keep the total honest", ok);
        }

        {
            // A length of exactly 16 splits perfectly at every level, so every internal node
            // covers a clean power-of-two range and the total-overlap shortcut fires
            // constantly. Checked exhaustively because this is the shape where an
            // implementation is most likely to look right for the wrong reason.
            std::vector<int> model;
            for (int i = 1; i <= 16; ++i) model.push_back(i);
            dsa::SegmentTree sums(model);
            contract::matches("segment: every range of a power-of-two length", sums, model);
        }

        {
            // 13 splits into 6 and 7, then 3/3 and 3/4, so the bottom row is ragged and
            // node ranges are not powers of two. Everything that assumed a perfect tree
            // stops working here, which is why the 4n allocation exists.
            std::vector<int> model;
            for (int i = 1; i <= 13; ++i) model.push_back(i);
            dsa::SegmentTree sums(model);
            contract::matches("segment: every range of a length that splits unevenly", sums, model);
        }

        {
            // The structure is one std::vector and owns nothing else, so it is copyable and
            // movable for free -- the same story as the open addressing hash table, and the
            // opposite of the first half of this chapter, where every tree owns raw nodes
            // and has its copy constructor deleted.
            dsa::SegmentTree original(std::vector<int>{1, 2, 3, 4});
            dsa::SegmentTree copy = original;

            copy.update(0, 100);

            check::equal("segment: the copy changed", copy.range_sum(0, 4), 109LL);
            check::equal("segment: the original did not", original.range_sum(0, 4), 10LL);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0 and look
        // like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
