// Every behaviour both range-sum structures must share, written once.
//
// segment-tree.test.cpp and fenwick-tree.test.cpp each call contract::run<TheStructure>()
// and get the whole suite.
//
// Unlike every other contract file in this repo, this one takes no `match` callback. There
// is no strengthening available: the two implementations have identical observable
// behaviour, neither has an extra invariant the other lacks, and inventing a hook nothing
// would use would be ceremony. What each file *does* have is its own set of cases about
// its own internals, and those live in the two drivers.
//
// It also needs no factory. Both structures are constructed from a std::vector<int>, so
// the template can simply write `SumT sums(values);` -- which is the C++ answer to the
// abstract Build() method the C# suite needs, and one more instance of the
// generics-versus-templates difference.
//
// What the suite does instead of hooks is check exhaustively. For anything up to about
// fifty elements it verifies **every** range -- all n(n+1)/2 of them -- against a
// straightforward loop over a model vector. There is no cleverness available to a
// structure that has to agree with a for-loop on 1275 different questions, and both of
// these are pure index arithmetic where an off-by-one in a bound or a bit trick very
// often affects only ranges of a particular shape: exactly one element, ending at the last
// index, spanning a power-of-two boundary. Hand-picked ranges miss those; enumerating all
// of them cannot.
//
// Not a catalogue item and never compiled on its own.
#pragma once

#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "../check.hpp"

namespace contract {

template <typename F>
inline void throws_out_of_range(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::out_of_range &) {
        check::is_true(label + " throws", true);
    }
}

template <typename F>
inline void throws_invalid_argument(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::invalid_argument &) {
        check::is_true(label + " throws", true);
    }
}

/// Checks the structure agrees with `model` about every element and every range there is.
template <typename SumT>
inline void matches(const std::string &label, const SumT &sums, const std::vector<int> &model) {
    check::equal(label + " length", sums.length(), model.size());

    bool values_ok = true;
    for (std::size_t i = 0; i < model.size(); ++i) {
        if (sums.value_at(i) != model[i]) values_ok = false;
    }
    check::is_true(label + " every element", values_ok);

    // Every range, including the empty ones at both ends. The model sums into a long long
    // for the same reason the structure does.
    bool ranges_ok = true;
    for (std::size_t left = 0; left <= model.size(); ++left) {
        if (sums.range_sum(left, left) != 0) ranges_ok = false;

        long long running = 0;
        for (std::size_t right = left + 1; right <= model.size(); ++right) {
            running += model[right - 1];
            if (sums.range_sum(left, right) != running) ranges_ok = false;
        }
    }
    check::is_true(label + " every range", ranges_ok);
}

/// The shared suite.
template <typename SumT>
inline void run(const std::string &prefix) {
    const std::string p = prefix + ": ";

    // ---------------- construction ----------------
    {
        // The smallest legal input, and where both implementations' index arithmetic is
        // most likely to fall off an end.
        SumT sums(std::vector<int>{7});
        check::equal(p + "single element length", sums.length(), std::size_t{1});
        check::equal(p + "single element value", sums.value_at(0), 7);
        check::equal(p + "single element range", sums.range_sum(0, 1), 7LL);
        check::equal(p + "single element empty range at 0", sums.range_sum(0, 0), 0LL);
        check::equal(p + "single element empty range at 1", sums.range_sum(1, 1), 0LL);
    }

    {
        const std::vector<int> model = {5, 3, 7, 1};
        SumT sums(model);
        matches(p + "four elements", sums, model);
    }

    {
        const std::vector<int> model = {1, 2, 3, 4, 5, 6, 7, 8};
        SumT sums(model);
        matches(p + "eight elements", sums, model);
    }

    {
        // Both structures are happiest when the length is a power of two and neither may
        // require it. The segment tree pads its bottom row; the Fenwick tree's slot ranges
        // stop short. Odd and prime lengths are where an implementation that assumed a
        // full tree stops working.
        bool ok = true;
        for (int n : {1, 2, 3, 5, 6, 7, 9, 11, 13, 15, 17, 31, 33}) {
            std::vector<int> model;
            for (int i = 1; i <= n; ++i) model.push_back(i);

            SumT sums(model);
            long long total = 0;
            for (int value : model) total += value;
            if (sums.range_sum(0, model.size()) != total) ok = false;
            if (sums.length() != model.size()) ok = false;

            for (std::size_t i = 0; i < model.size(); ++i) {
                if (sums.value_at(i) != model[i]) ok = false;
                if (sums.range_sum(i, i + 1) != model[i]) ok = false;
            }
        }
        check::is_true(p + "lengths that are not powers of two", ok);
    }

    {
        // Nothing may be using 0 to mean "no value here" -- a real temptation when the
        // internal array starts out zeroed.
        std::vector<int> model(10, 0);
        SumT sums(model);
        matches(p + "all zeros", sums, model);

        sums.update(4, 1);
        model[4] = 1;
        matches(p + "all zeros with one one", sums, model);
    }

    {
        // Sums are not magnitudes: a range may total to a negative number or to zero. An
        // implementation using a sum of 0 as a sentinel for an empty slot fails here.
        const std::vector<int> model = {-5, 3, 2, -10, 0, 7};
        SumT sums(model);
        matches(p + "negative values", sums, model);
        check::equal(p + "a negative total", sums.range_sum(0, 6), -3LL);
    }

    {
        // A structure over no elements has no meaningful root and no valid index, and both
        // implementations size their internal arrays from the length -- so this is rejected
        // at construction rather than being allowed to fail later. std::invalid_argument
        // rather than std::out_of_range: an empty vector is not an index that is out of
        // range, it is an argument that makes no sense.
        throws_invalid_argument(p + "constructing from nothing",
                                []() { SumT sums{std::vector<int>{}}; });
    }

    {
        // Keeping the caller's vector would let them change the elements without the sums
        // being told. In C++ it would be worse than a stale answer: the constructor takes a
        // const reference, so a structure that held on to it would be holding a reference
        // to something that may already have been destroyed.
        std::vector<int> values = {1, 2, 3, 4};
        SumT sums(values);
        values[0] = 999;

        check::equal(p + "does not alias its input: value", sums.value_at(0), 1);
        check::equal(p + "does not alias its input: total", sums.range_sum(0, 4), 10LL);
    }

    // ---------------- update ----------------
    {
        std::vector<int> model = {5, 3, 7, 1};
        SumT sums(model);

        sums.update(1, 10);
        model[1] = 10;
        matches(p + "after updating the middle", sums, model);

        sums.update(0, -2);
        model[0] = -2;
        matches(p + "after updating the first", sums, model);

        sums.update(3, 0);
        model[3] = 0;
        matches(p + "after updating the last", sums, model);
    }

    {
        // The distinction that matters for the Fenwick tree, whose native operation is add:
        // it has to compute the delta from what was there before, and a version that just
        // adds the new value passes the first update and fails the second.
        SumT sums(std::vector<int>{1, 1, 1, 1});

        sums.update(2, 5);
        check::equal(p + "update sets: value", sums.value_at(2), 5);
        check::equal(p + "update sets: total", sums.range_sum(0, 4), 8LL);

        sums.update(2, 5);
        check::equal(p + "updating to the same value again: value", sums.value_at(2), 5);
        check::equal(p + "updating to the same value again: total", sums.range_sum(0, 4), 8LL);

        sums.update(2, 1);
        check::equal(p + "update back down", sums.range_sum(0, 4), 4LL);
    }

    {
        // Each index updated in turn and the whole structure re-verified, so an off-by-one
        // affecting only the first or last position -- the usual shape of a Fenwick bug --
        // is caught at that index rather than statistically.
        std::vector<int> model = {1, 2, 3, 4, 5, 6, 7, 8, 9};
        SumT sums(model);

        for (std::size_t i = 0; i < model.size(); ++i) {
            model[i] = 100 + static_cast<int>(i);
            sums.update(i, model[i]);
            matches(p + "after updating index " + std::to_string(i), sums, model);
        }
    }

    {
        // value_at and range_sum are two views of the same data, and in the Fenwick tree
        // they come from two different arrays that must agree. An update that writes the
        // stored value before computing the delta -- so the delta is zero -- leaves
        // value_at right and every sum wrong, and only comparing them catches it.
        std::mt19937 rng(20260828);
        std::uniform_int_distribution<int> where(0, 29);
        std::uniform_int_distribution<int> what(-50, 50);

        std::vector<int> model(30, 0);
        SumT sums(model);
        bool ok = true;

        for (int step = 0; step < 300 && ok; ++step) {
            const std::size_t index = static_cast<std::size_t>(where(rng));
            const int value = what(rng);

            model[index] = value;
            sums.update(index, value);

            long long total = 0;
            for (std::size_t i = 0; i < model.size(); ++i) {
                total += model[i];
                if (sums.value_at(i) != model[i]) ok = false;
                if (sums.range_sum(0, i + 1) != total) ok = false;
            }
        }
        check::is_true(p + "updating then summing agrees with value_at", ok);
    }

    // ---------------- index and range validation ----------------
    {
        // Note what is missing compared with the C# suite: there are no cases for a
        // negative index, because std::size_t is unsigned and one does not exist. A caller
        // who passes -1 gets a colossal positive number, which the same `>= length()` check
        // rejects. That is the standing story of this repo's C++ half.
        SumT sums(std::vector<int>{1, 2, 3});

        throws_out_of_range(p + "value_at past the end", [&sums]() { sums.value_at(3); });
        throws_out_of_range(p + "value_at far past the end", [&sums]() { sums.value_at(9999); });
        throws_out_of_range(p + "update past the end", [&sums]() { sums.update(3, 0); });
        throws_out_of_range(p + "range past the end", [&sums]() { sums.range_sum(0, 4); });
        throws_out_of_range(p + "range with the ends swapped", [&sums]() { sums.range_sum(2, 1); });
    }

    {
        // right_exclusive == length is in range and is the whole array; left ==
        // right_exclusive is empty and is 0 rather than an error. Both are consequences of
        // the half-open convention, and both are the boundary a validation written with the
        // wrong comparison gets wrong.
        SumT sums(std::vector<int>{1, 2, 3});

        check::equal(p + "the full range", sums.range_sum(0, 3), 6LL);
        check::equal(p + "the empty range at the start", sums.range_sum(0, 0), 0LL);
        check::equal(p + "the empty range at the end", sums.range_sum(3, 3), 0LL);
        check::equal(p + "the last element alone", sums.range_sum(2, 3), 3LL);
    }

    // ---------------- overflow ----------------
    {
        // Ten thousand elements of a million each sum to 10^10, which does not fit in a
        // 32-bit type. An implementation whose internal array or accumulator is int returns
        // a plausible negative number here rather than crashing -- the worst kind of wrong
        // answer, and the reason every sum in these files is a long long.
        const int n = 10000;
        const int each = 1000000;
        std::vector<int> model(static_cast<std::size_t>(n), each);
        SumT sums(model);

        check::equal(p + "ten billion", sums.range_sum(0, static_cast<std::size_t>(n)),
                     10000000000LL);
        check::equal(p + "five billion", sums.range_sum(0, static_cast<std::size_t>(n) / 2),
                     5000000000LL);
    }

    {
        // The pair that overflows a subtraction. A Fenwick update computing its delta as
        // `value - values_[index]` in int arithmetic hits signed overflow here, which in
        // C++ is undefined behaviour rather than merely a wrong number.
        SumT sums(std::vector<int>{2147483647, -2147483647 - 1, 2147483647});

        check::equal(p + "extreme first", sums.range_sum(0, 1), 2147483647LL);
        check::equal(p + "extreme pair", sums.range_sum(0, 2), -1LL);
        check::equal(p + "extreme triple", sums.range_sum(0, 3), 2147483646LL);

        sums.update(0, -2147483647 - 1);
        check::equal(p + "extreme after a swing", sums.range_sum(0, 3), -2147483649LL);
        check::equal(p + "extreme value survived", sums.value_at(0), -2147483647 - 1);
    }

    // ---------------- exhaustive, then volume ----------------
    {
        // Fifty elements is 1275 distinct ranges, all checked against a loop, after a round
        // of updates so the structure is not just reporting what it was built with. This is
        // the case that catches a bound only wrong for ranges crossing a particular
        // internal boundary.
        std::mt19937 rng(20260828);
        std::uniform_int_distribution<int> what(-100, 100);

        std::vector<int> model;
        for (int i = 0; i < 50; ++i) model.push_back(what(rng));

        SumT sums(model);
        matches(p + "exhaustive over fifty elements", sums, model);

        for (std::size_t i = 0; i < model.size(); i += 3) {
            model[i] = what(rng) * 10;
            sums.update(i, model[i]);
        }
        matches(p + "exhaustive after updates", sums, model);
    }

    {
        // Five thousand pseudo-random operations against a plain vector model, which
        // answers range sums with a loop -- the O(n) work this half of the chapter exists
        // to avoid, and fine here because a model only has to be obviously correct.
        //
        // Ten thousand elements also makes the difference visible in the other direction:
        // if the structure's own range_sum is secretly linear, this is where the suite
        // starts taking noticeable time.
        const std::size_t n = 10000;
        std::mt19937 rng(20260828);
        std::uniform_int_distribution<int> what(-1000, 1000);
        std::uniform_int_distribution<std::size_t> where(0, n - 1);
        std::uniform_int_distribution<int> coin(0, 1);

        std::vector<int> model;
        model.reserve(n);
        for (std::size_t i = 0; i < n; ++i) model.push_back(what(rng));

        SumT sums(model);
        bool ok = true;

        for (int step = 0; step < 5000 && ok; ++step) {
            if (coin(rng) == 0) {
                const std::size_t index = where(rng);
                const int value = what(rng);
                model[index] = value;
                sums.update(index, value);
            } else {
                const std::size_t left = where(rng);
                std::uniform_int_distribution<std::size_t> upper(left, n);
                const std::size_t right = upper(rng);

                long long expected = 0;
                for (std::size_t i = left; i < right; ++i) expected += model[i];
                if (sums.range_sum(left, right) != expected) ok = false;
            }
        }
        check::is_true(p + "mixed traffic at volume agrees with a plain vector", ok);
    }
}

} // namespace contract
