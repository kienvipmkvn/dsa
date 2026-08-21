#include "dynamic-array.hpp"
#include "../check.hpp"

#include <stdexcept>
#include <string>

// Runs `body` and reports whether it threw std::out_of_range.
template <typename F>
static void throws_out_of_range(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::out_of_range &) {
        check::is_true(label + " throws", true);
    }
}

int main() {
    {
        dsa::DynamicArray a;
        check::equal("fresh size", a.size(), std::size_t{0});
        check::equal("fresh capacity", a.capacity(), std::size_t{0});
        check::is_true("fresh is empty", a.empty());
    }

    {
        // Capacity must follow 0 -> 1 -> 2 -> 4 -> 4 -> 8, and size must track
        // every push exactly.
        dsa::DynamicArray a;
        const std::size_t expected_capacity[] = {1, 2, 4, 4, 8};
        for (std::size_t i = 0; i < 5; ++i) {
            a.push_back(static_cast<int>(i) * 10);
            check::equal("size after push " + std::to_string(i), a.size(), i + 1);
            check::equal("capacity after push " + std::to_string(i), a.capacity(),
                         expected_capacity[i]);
        }
        check::is_true("not empty after pushes", !a.empty());

        // Everything survived the reallocations.
        for (std::size_t i = 0; i < 5; ++i) {
            check::equal("value at " + std::to_string(i), a[i], static_cast<int>(i) * 10);
        }
    }

    {
        // operator[] returns a reference, so writing through it sticks.
        dsa::DynamicArray a;
        a.push_back(1);
        a.push_back(2);
        a[0] = 99;
        check::equal("write through operator[]", a[0], 99);
        check::equal("neighbour untouched", a[1], 2);
    }

    {
        dsa::DynamicArray a;
        a.push_back(7);
        a.push_back(8);
        a.push_back(9);
        const std::size_t capacity_before = a.capacity();

        check::equal("pop returns last", a.pop_back(), 9);
        check::equal("size drops", a.size(), std::size_t{2});
        check::equal("pop keeps capacity", a.capacity(), capacity_before);
        check::equal("pop again", a.pop_back(), 8);
        check::equal("pop last one", a.pop_back(), 7);
        check::is_true("empty after popping all", a.empty());

        throws_out_of_range("pop on empty", [&a]() { a.pop_back(); });
    }

    {
        dsa::DynamicArray a;
        a.push_back(5);
        check::equal("at in range", a.at(0), 5);
        throws_out_of_range("at past end", [&a]() { a.at(1); });
        throws_out_of_range("at way past end", [&a]() { a.at(99); });

        // Slot 1 exists in the buffer after a grow, but is not a live element.
        a.push_back(6);
        a.push_back(7); // capacity is now 4, size is 3
        throws_out_of_range("at unused capacity", [&a]() { a.at(3); });
    }

    {
        // Push enough to force several grows and confirm nothing is lost.
        dsa::DynamicArray a;
        for (int i = 0; i < 1000; ++i) a.push_back(i);
        check::equal("bulk size", a.size(), std::size_t{1000});
        check::equal("bulk capacity", a.capacity(), std::size_t{1024});

        bool all_match = true;
        for (int i = 0; i < 1000; ++i) {
            if (a[static_cast<std::size_t>(i)] != i) all_match = false;
        }
        check::is_true("bulk values intact", all_match);
    }

    return check::report();
}
