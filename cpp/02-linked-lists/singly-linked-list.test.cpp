#include "singly-linked-list.hpp"
#include "linked-list-contract.hpp"

#include <stdexcept>
#include <string>
#include <vector>

// The whole shared suite runs first (see linked-list-contract.hpp), then the few
// cases that only matter when nodes point one way.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed
// up to that point -- so the run stops at the first thing left to write instead of
// calling std::terminate, and still exits non-zero. An out_of_range from a finished
// method is a real result and is not caught here.
int main() {
    try {
        contract::run<dsa::SinglyLinkedList>(
            "singly",
            [](const std::string &label, dsa::SinglyLinkedList &list, const std::vector<int> &expected) {
                contract::forward_match(label, list, expected);
            });

        {
            // With no back-pointer, every pop_back has to walk the chain again to
            // learn which node is now last. Getting that wrong usually leaves tail_
            // pointing at a node that has just been deleted, which only shows up on
            // the next push -- and by then the damage is a dangling pointer, not a
            // wrong answer.
            dsa::SinglyLinkedList list;
            contract::fill(list, {1, 2, 3, 4, 5});

            bool tail_ok = true;
            for (int expected = 5; expected >= 1; --expected) {
                if (list.pop_back() != expected) tail_ok = false;
                if (list.size() != static_cast<std::size_t>(expected - 1)) tail_ok = false;

                if (!list.empty()) {
                    if (list.back() != expected - 1) tail_ok = false;
                    list.push_back(99);
                    if (list.pop_back() != 99) tail_ok = false;
                    if (list.back() != expected - 1) tail_ok = false;
                }
            }
            check::is_true("singly: pop_back finds the new tail each time", tail_ok);
            check::is_true("singly: empty after repeated pop_back", list.empty());
        }

        {
            // A recursive reverse is one stack frame per node, so it dies somewhere
            // in the tens of thousands. The three-pointer loop does not care how long
            // the list is.
            dsa::SinglyLinkedList list;
            for (int i = 0; i < 100000; ++i) list.push_front(i);

            list.reverse();

            check::equal("singly: long reverse size", list.size(), std::size_t{100000});
            check::equal("singly: long reverse front", list.front(), 0);
            check::equal("singly: long reverse back", list.back(), 99999);
            check::equal("singly: long reverse index_of", list.index_of(0), std::size_t{0});
        }

        {
            // Removing from the middle leaves the rest intact and self-consistent --
            // and the node that came out is gone for good, which valgrind or
            // -fsanitize=address would confirm. Plain asserts cannot see a leak, so
            // the discipline has to come from the code, not the tests:
            //   clang++ -std=c++20 -fsanitize=address 02-linked-lists\singly-linked-list.test.cpp
            dsa::SinglyLinkedList list;
            contract::fill(list, {1, 2, 3, 4});
            check::equal("singly: remove from middle returns it", list.remove_at(1), 2);
            check::equal("singly: chain closed up", list.to_vector(), std::vector<int>({1, 3, 4}));
            check::equal("singly: index_of after removal", list.index_of(3), std::size_t{1});
            check::is_true("singly: removed value is gone", !list.contains(2));
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
