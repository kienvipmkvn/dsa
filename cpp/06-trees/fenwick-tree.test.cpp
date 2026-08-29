#include "fenwick-tree.hpp"
#include "range-sum-contract.hpp"

#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// The whole shared suite runs first, then the cases about the two things specific to this
// structure: that everything is built out of prefix sums, and that the whole thing is an
// off-by-one waiting to happen.
//
// A Fenwick tree's correctness is not visible from its code the way a segment tree's is, so
// its tests carry more of the weight. Almost every bug here is an index that is one out --
// a walk that starts at index rather than index + 1, a bound written <= where it should be
// <, a prefix that includes one element too many -- and each of those breaks only some
// lengths and some positions. Hence the emphasis below on boundaries: powers of two, one
// either side of them, and the very first and very last element of every array.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up to
// that point.
int main() {
    try {
        contract::run<dsa::FenwickTree>("fenwick");

        {
            // range_sum(0, k) for every k is the operation the structure natively performs,
            // and everything else is two of these subtracted. Checking all of them against a
            // running total is the most direct test there is of the downward walk.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> what(-100, 100);

            std::vector<int> model;
            for (int i = 0; i < 64; ++i) model.push_back(what(rng));
            dsa::FenwickTree sums(model);

            bool ok = sums.range_sum(0, 0) == 0;
            long long running = 0;
            for (std::size_t k = 1; k <= model.size(); ++k) {
                running += model[k - 1];
                if (sums.range_sum(0, k) != running) ok = false;
            }
            check::is_true("fenwick: prefix sums at every length", ok);
        }

        {
            // Where the bit trick's boundaries are. A slot's range length is its lowest set
            // bit, so the largest slot in a tree of length n is the largest power of two at
            // most n -- and a walk whose bound is one out drops the update to the last
            // element for exactly the lengths where that slot is the last one.
            //
            // Every length here is a power of two or one either side, and each is checked
            // exhaustively: every range compared, before and after touching the two elements
            // an off-by-one reaches.
            for (int n : {1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65}) {
                std::vector<int> model;
                for (int i = 1; i <= n; ++i) model.push_back(i);

                dsa::FenwickTree sums(model);
                contract::matches("fenwick: length " + std::to_string(n), sums, model);

                model[0] = 1000;
                sums.update(0, 1000);
                model[static_cast<std::size_t>(n) - 1] = -1000;
                sums.update(static_cast<std::size_t>(n) - 1, -1000);
                contract::matches("fenwick: length " + std::to_string(n) + " after the ends move",
                                  sums, model);
            }
        }

        {
            // The single most common Fenwick bug, isolated. The upward walk's bound decides
            // whether the final slot is written, and for many lengths the last element lives
            // only in slots the walk visits last -- so an update to it silently does nothing
            // to the total while value_at keeps reporting the new value.
            bool ok = true;
            for (int n : {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 16, 17}) {
                const std::size_t size = static_cast<std::size_t>(n);
                dsa::FenwickTree sums(std::vector<int>(size, 0));

                sums.update(size - 1, 42);

                if (sums.value_at(size - 1) != 42) ok = false;
                if (sums.range_sum(0, size) != 42) ok = false;
                if (sums.range_sum(size - 1, size) != 42) ok = false;
                if (sums.range_sum(0, size - 1) != 0) ok = false;
            }
            check::is_true("fenwick: updating the last element reaches the total", ok);
        }

        {
            // The mirror. Public index 0 becomes internal index 1, whose lowest set bit is
            // 1, so its walk visits 1, 2, 4, 8, ... -- every power of two. A walk that
            // forgot the +1 would start at internal index 0, where the lowest set bit is 0
            // and the loop never advances.
            bool ok = true;
            for (int n : {1, 2, 3, 5, 8, 13, 16, 17}) {
                const std::size_t size = static_cast<std::size_t>(n);
                dsa::FenwickTree sums(std::vector<int>(size, 0));

                sums.update(0, 7);

                if (sums.value_at(0) != 7) ok = false;
                if (sums.range_sum(0, 1) != 7) ok = false;
                if (sums.range_sum(0, size) != 7) ok = false;
                if (sums.range_sum(1, size) != 0) ok = false;
            }
            check::is_true("fenwick: updating the first element reaches the total", ok);
        }

        {
            // The O(n) build and n separate O(log n) updates are two different algorithms
            // that must produce the same structure. Building from zeros and then updating
            // every position is the slow route; the constructor is the fast one. They may
            // not disagree about a single answer.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> what(-500, 500);
            bool ok = true;

            for (int n : {1, 2, 5, 8, 13, 16, 33, 100}) {
                const std::size_t size = static_cast<std::size_t>(n);
                std::vector<int> model;
                for (std::size_t i = 0; i < size; ++i) model.push_back(what(rng));

                dsa::FenwickTree built(model);

                dsa::FenwickTree updated(std::vector<int>(size, 0));
                for (std::size_t i = 0; i < size; ++i) updated.update(i, model[i]);

                for (std::size_t left = 0; left <= size; ++left) {
                    for (std::size_t right = left; right <= size; ++right) {
                        if (built.range_sum(left, right) != updated.range_sum(left, right)) {
                            ok = false;
                        }
                    }
                }
            }
            check::is_true("fenwick: building agrees with updating one at a time", ok);
        }

        {
            // The structure keeps a second copy of the raw values so update can compute a
            // delta and value_at can answer in O(1). Two representations of the same data
            // that must agree -- the situation every other file in this repo warns about --
            // so it is worth a case that hammers exactly that agreement.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> what(-1000, 1000);
            std::uniform_int_distribution<std::size_t> where(0, 99);

            std::vector<int> model(100, 0);
            dsa::FenwickTree sums(model);
            bool ok = true;

            for (int step = 0; step < 2000; ++step) {
                const std::size_t index = where(rng);
                const int value = what(rng);

                model[index] = value;
                sums.update(index, value);
                if (sums.value_at(index) != value) ok = false;
            }
            check::is_true("fenwick: value_at stays correct through many updates", ok);

            long long running = 0;
            for (std::size_t i = 0; i < model.size(); ++i) {
                running += model[i];
                if (sums.value_at(i) != model[i]) ok = false;
                if (sums.range_sum(0, i + 1) != running) ok = false;
            }
            check::is_true("fenwick: and the sums agree with it afterwards", ok);
        }

        {
            // Same shape as the segment tree's version. Both walks are driven by the number
            // of set bits in an index, so both are at most log2(n) steps -- and a prefix_sum
            // written as a plain loop from 1 to count, which is a perfectly correct way to
            // get the right answer, is O(n) and takes this case from instant to minutes.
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

            dsa::FenwickTree sums(model);
            check::equal("fenwick: the total of a hundred thousand", sums.range_sum(0, n), total);

            bool ok = true;
            for (int step = 0; step < 20000 && ok; ++step) {
                const std::size_t left = where(rng);
                std::uniform_int_distribution<std::size_t> upper(left, n);
                const std::size_t right = upper(rng);

                if (sums.range_sum(left, right) != sums.range_sum(0, right) - sums.range_sum(0, left)) {
                    ok = false;
                }
            }
            check::is_true("fenwick: queries on a large tree are not secretly linear", ok);
        }

        {
            const std::size_t n = 50000;
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> what(-1000, 1000);
            std::uniform_int_distribution<std::size_t> where(0, n - 1);

            std::vector<int> model(n, 0);
            dsa::FenwickTree sums(model);
            long long total = 0;
            bool ok = true;

            for (int step = 0; step < 20000 && ok; ++step) {
                const std::size_t index = where(rng);
                const int value = what(rng);

                total += value - model[index];
                model[index] = value;
                sums.update(index, value);

                if (sums.range_sum(0, n) != total) ok = false;
                if (sums.value_at(index) != value) ok = false;
            }
            check::is_true("fenwick: interleaved updates and queries on a large tree", ok);
        }
    } catch (const std::logic_error &e) {
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
