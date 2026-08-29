#include "hash-set.hpp"

#include "../check.hpp"

#include <algorithm>
#include <cstddef>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

// HashSet's own suite. There is no shared contract to run -- HashSet has no put or get,
// because a set has no values -- and there is only one implementation, so a shared file
// would have one caller and be doing no work.
//
// It is also a deliberately short file, and that is the point of the item. HashSet owns
// a HashTableOpenAddressing that hash-table-open-addressing.test.cpp has already tested
// to death, so nothing here re-tests hashing, collisions, growth or tombstones. What is
// left is exactly the part composition did not give away for free: that add reports
// newness, and that the three set operations combine two sets correctly without
// disturbing either.
//
// Compare this file's length with the one it delegates to. That ratio is the argument
// for composition, stated in tests rather than in prose.
namespace {

std::vector<std::string> sorted(std::vector<std::string> values) {
    std::sort(values.begin(), values.end());
    return values;
}

dsa::HashSet set_of(const std::vector<std::string> &values) {
    dsa::HashSet set;
    for (const std::string &value : values) set.add(value);
    return set;
}

void holds(const std::string &label, const dsa::HashSet &set, std::vector<std::string> expected) {
    std::sort(expected.begin(), expected.end());
    check::equal(label + " size", set.size(), expected.size());
    check::equal(label + " empty", set.empty(), expected.empty());
    check::equal(label + " to_vector", sorted(set.to_vector()), expected);

    bool ok = true;
    for (const std::string &value : expected) {
        if (!set.contains(value)) ok = false;
    }
    check::is_true(label + " contains everything", ok);
}

} // namespace

int main() {
    try {
        // ---------------- empty set ----------------
        {
            dsa::HashSet set;
            holds("set: fresh", set, {});
            check::is_true("set: fresh contains", !set.contains("anything"));
            check::is_true("set: fresh remove", !set.remove("anything"));
        }

        // ---------------- add: the only method that is not a delegation ----------------
        {
            // The whole reason add returns bool. `if (set.add(x))` is how "have I seen
            // this before?" is written, and a set that always returns true -- or that
            // returns whatever put returned, which is nothing -- makes the idiom useless
            // while still storing the right values.
            dsa::HashSet set;
            check::is_true("set: add a new value", set.add("cat"));
            check::is_true("set: add another new value", set.add("dog"));
            check::is_true("set: add a duplicate", !set.add("cat"));
            check::is_true("set: add it again", !set.add("cat"));
            holds("set: after the duplicates", set, {"cat", "dog"});
        }

        {
            // A set is not a bag. Adding "cat" a hundred times leaves one "cat".
            dsa::HashSet set;
            for (int i = 0; i < 100; ++i) set.add("cat");
            holds("set: a hundred adds of one value", set, {"cat"});
        }

        {
            // A value built by concatenation is a different object with the same
            // characters. std::string compares contents, so the straightforward version
            // is right -- this catches a comparison of pointers or of .c_str().
            dsa::HashSet set;
            set.add("deploy-service");

            std::string built = "deploy";
            built += "-";
            built += "service";

            check::is_true("set: values compared by content", set.contains(built));
            check::is_true("set: and not re-added", !set.add(built));
            check::equal("set: size unchanged", set.size(), std::size_t{1});
        }

        {
            // The empty string is a perfectly good value and must not be a sentinel.
            dsa::HashSet set;
            set.add("");
            set.add("a");
            holds("set: the empty string is a value", set, {"", "a"});
            check::is_true("set: and is removable", set.remove(""));
            holds("set: after removing it", set, {"a"});
        }

        // ---------------- remove and clear ----------------
        {
            dsa::HashSet set = set_of({"a", "b", "c"});

            check::is_true("set: remove reports true", set.remove("b"));
            holds("set: after remove", set, {"a", "c"});
            check::is_true("set: remove again is false", !set.remove("b"));
            check::equal("set: size after a failed remove", set.size(), std::size_t{2});
        }

        {
            dsa::HashSet set = set_of({"a", "b"});
            set.remove("a");
            set.remove("b");
            holds("set: emptied", set, {});
            check::is_true("set: value can be added back", set.add("a"));
            holds("set: refilled", set, {"a"});
        }

        {
            dsa::HashSet set = set_of({"a", "b", "c"});
            set.clear();
            holds("set: cleared", set, {});
            check::is_true("set: cleared contains", !set.contains("a"));
            check::is_true("set: reusable after clear", set.add("d"));
            check::is_true("set: and old values are new again", set.add("a"));
            holds("set: refilled after clear", set, {"a", "d"});
        }

        // ---------------- set operations ----------------
        {
            const dsa::HashSet a = set_of({"1", "2", "3"});
            const dsa::HashSet b = set_of({"3", "4", "5"});

            holds("set: union", a.set_union(b), {"1", "2", "3", "4", "5"});
            holds("set: intersect", a.intersect(b), {"3"});
            holds("set: except", a.except(b), {"1", "2"});

            // Neither operand was touched. An operation that adds into *this and returns
            // it is the easy mistake, and it is why every case re-checks both -- and why
            // all three are const member functions, which makes the compiler check it
            // too.
            holds("set: a is unchanged", a, {"1", "2", "3"});
            holds("set: b is unchanged", b, {"3", "4", "5"});
        }

        {
            // The asymmetry is the thing to notice, and it is why except's loop has to
            // be over *this while the other two are free to walk whichever set is
            // smaller.
            const dsa::HashSet a = set_of({"1", "2", "3"});
            const dsa::HashSet b = set_of({"3", "4", "5"});

            check::equal("set: union is symmetric", sorted(a.set_union(b).to_vector()),
                         sorted(b.set_union(a).to_vector()));
            check::equal("set: intersect is symmetric", sorted(a.intersect(b).to_vector()),
                         sorted(b.intersect(a).to_vector()));

            holds("set: a except b", a.except(b), {"1", "2"});
            holds("set: b except a", b.except(a), {"4", "5"});
        }

        {
            const dsa::HashSet a = set_of({"1", "2"});
            const dsa::HashSet b = set_of({"3", "4"});

            holds("set: disjoint union", a.set_union(b), {"1", "2", "3", "4"});
            holds("set: disjoint intersect", a.intersect(b), {});
            holds("set: disjoint except", a.except(b), {"1", "2"});
        }

        {
            const dsa::HashSet a = set_of({"1", "2", "3"});
            const dsa::HashSet b = set_of({"1", "2", "3"});

            holds("set: identical union", a.set_union(b), {"1", "2", "3"});
            holds("set: identical intersect", a.intersect(b), {"1", "2", "3"});
            holds("set: identical except", a.except(b), {});
        }

        {
            // The identities, which are where an implementation that assumes both sets
            // are non-empty falls over.
            const dsa::HashSet a = set_of({"1", "2"});
            const dsa::HashSet empty;

            holds("set: union with empty", a.set_union(empty), {"1", "2"});
            holds("set: empty union", empty.set_union(a), {"1", "2"});
            holds("set: intersect with empty", a.intersect(empty), {});
            holds("set: empty intersect", empty.intersect(a), {});
            holds("set: except empty", a.except(empty), {"1", "2"});
            holds("set: empty except", empty.except(a), {});
        }

        {
            // intersect is allowed to walk whichever set is smaller, so both orderings
            // must give the same answer -- including when the size difference is large
            // enough that the two code paths definitely differ.
            const dsa::HashSet small = set_of({"5", "500"});
            dsa::HashSet large;
            for (int i = 0; i < 1000; ++i) large.add(std::to_string(i));

            holds("set: small intersect large", small.intersect(large), {"5", "500"});
            holds("set: large intersect small", large.intersect(small), {"5", "500"});
            check::equal("set: union of very different sizes", small.set_union(large).size(),
                         std::size_t{1000});
            check::equal("set: large except small", large.except(small).size(), std::size_t{998});
            holds("set: small except large", small.except(large), {});
        }

        {
            // Degenerate but legal, and it catches anything that mutates an operand
            // mid-loop: a.set_union(a) that adds into `a` while walking `a` either loops
            // forever or reads a rearranged array.
            const dsa::HashSet a = set_of({"1", "2", "3"});

            holds("set: union with itself", a.set_union(a), {"1", "2", "3"});
            holds("set: intersect with itself", a.intersect(a), {"1", "2", "3"});
            holds("set: except itself", a.except(a), {});
            holds("set: and is unchanged", a, {"1", "2", "3"});
        }

        {
            // The C++-only case, and the reason this file's inner table is the open
            // addressing one rather than the chaining one. The three operations return a
            // HashSet by value, which requires HashSet to be movable, which requires
            // every member to be -- and HashTableChaining owns raw nodes, so it has a
            // destructor, no implicit move, and a deleted copy. Read the heading in
            // hash-set.hpp.
            //
            // Chaining these calls returns three temporaries in a row. If it compiles at
            // all, the moves are working.
            const dsa::HashSet a = set_of({"1", "2", "3", "4"});
            const dsa::HashSet b = set_of({"3", "4", "5", "6"});
            const dsa::HashSet c = set_of({"4", "6", "8"});

            holds("set: chained operations", a.set_union(b).intersect(c).except(set_of({"8"})),
                  {"4", "6"});
        }

        // ---------------- volume ----------------
        {
            // What a set is actually used for. Ten thousand adds drawn from a thousand
            // distinct values leaves a thousand, and add tells you which nine thousand
            // were repeats.
            dsa::HashSet set;
            int accepted = 0;
            for (int i = 0; i < 10000; ++i) {
                if (set.add("value-" + std::to_string(i % 1000))) ++accepted;
            }

            check::equal("set: accepted the distinct values only", accepted, 1000);
            check::equal("set: deduplicated size", set.size(), std::size_t{1000});
            check::equal("set: deduplicated to_vector", set.to_vector().size(), std::size_t{1000});
        }

        {
            // 2000 pseudo-random operations against a std::set in lockstep, with a small
            // value space so that adds and removes of the same value keep colliding. The
            // seed is fixed, so a failure is reproducible.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> op(0, 5);
            std::uniform_int_distribution<int> which(0, 39);

            dsa::HashSet set;
            std::set<std::string> model;
            bool agreed = true;

            for (int step = 0; step < 2000 && agreed; ++step) {
                const std::string value = "v" + std::to_string(which(rng));

                switch (op(rng)) {
                case 0:
                case 1:
                case 2:
                    if (set.add(value) != model.insert(value).second) agreed = false;
                    break;
                case 3:
                case 4:
                    if (set.remove(value) != (model.erase(value) > 0)) agreed = false;
                    break;
                case 5:
                    if (model.size() > 25) {
                        set.clear();
                        model.clear();
                    }
                    break;
                }

                if (set.size() != model.size()) agreed = false;
                if (set.contains(value) != (model.count(value) > 0)) agreed = false;
            }

            check::is_true("set: mixed traffic agrees with std::set", agreed);
            holds("set: final state after mixed traffic", set,
                  std::vector<std::string>(model.begin(), model.end()));
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0 and
        // look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
