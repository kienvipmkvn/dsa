#include "doubly-linked-list.hpp"
#include "linked-list-contract.hpp"
#include "singly-linked-list.hpp" // only to compare sizeof at the bottom

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// The same shared suite the singly linked list runs, but with a stricter `match`:
// this one walks the chain backwards too. That single lambda is what makes every
// inherited case -- insert, remove, reverse, the 2000-step random run -- double as a
// check that the prev pointers were maintained, which is the bug this structure is
// prone to and the one a forwards-only test can never see.
int main() {
    try {
        contract::run<dsa::DoublyLinkedList>(
            "doubly",
            [](const std::string &label, dsa::DoublyLinkedList &list, const std::vector<int> &expected) {
                contract::forward_match(label, list, expected);
                const std::vector<int> backwards(expected.rbegin(), expected.rend());
                check::equal(label + " to_vector_reversed", list.to_vector_reversed(), backwards);
            });

        {
            dsa::DoublyLinkedList list;
            check::equal("doubly: reversed view of empty", list.to_vector_reversed(),
                         std::vector<int>{});
        }

        {
            // The contract's match already checks the backward walk, so this reads as
            // a plain sequence of edits -- each line is really two assertions.
            dsa::DoublyLinkedList list;
            const auto both_ways = [](const std::string &label, dsa::DoublyLinkedList &l,
                                      const std::vector<int> &expected) {
                check::equal(label + " forwards", l.to_vector(), expected);
                const std::vector<int> backwards(expected.rbegin(), expected.rend());
                check::equal(label + " backwards", l.to_vector_reversed(), backwards);
            };

            list.push_back(2);
            both_ways("doubly: push_back", list, {2});

            list.push_front(1);
            both_ways("doubly: push_front", list, {1, 2});

            list.insert_at(2, 4);
            both_ways("doubly: append via insert_at", list, {1, 2, 4});

            list.insert_at(2, 3); // into the middle: the node behind it must point back
            both_ways("doubly: insert into middle", list, {1, 2, 3, 4});

            list.remove_at(1); // out of the middle: so must the node closing the gap
            both_ways("doubly: remove from middle", list, {1, 3, 4});

            list.remove(4); // the tail
            both_ways("doubly: remove tail", list, {1, 3});

            list.pop_front(); // the head
            both_ways("doubly: pop head", list, {3});

            list.reverse();
            both_ways("doubly: reverse single", list, {3});

            list.clear();
            both_ways("doubly: cleared", list, {});
        }

        {
            // node_at walks in from the nearer end. The far half is the interesting
            // one: an off-by-one in the backward walk lands one node short.
            dsa::DoublyLinkedList list;
            for (int i = 0; i < 1000; ++i) list.push_back(i);

            check::equal("doubly: at(0)", list.at(0), 0);
            check::equal("doubly: at(1)", list.at(1), 1);
            check::equal("doubly: at(499)", list.at(499), 499);
            check::equal("doubly: at(500)", list.at(500), 500);
            check::equal("doubly: at(501)", list.at(501), 501);
            check::equal("doubly: at(998)", list.at(998), 998);
            check::equal("doubly: at(999)", list.at(999), 999);
            contract::throws_out_of_range("doubly: at(1000)", [&list]() { list.at(1000); });

            list.at(999) = -1;
            list.at(500) = -2;
            check::equal("doubly: write through at() at the far end", list.back(), -1);
            check::equal("doubly: write through at() in the middle", list.at(500), -2);
        }

        {
            // Not a timing test -- but pop_back here reads prev instead of walking,
            // so draining 100k elements finishes instantly. The same loop on a singly
            // linked list would be O(n^2) and take minutes, which is the whole
            // argument for the extra pointer.
            dsa::DoublyLinkedList list;
            for (int i = 0; i < 100000; ++i) list.push_back(i);

            bool drained_ok = true;
            for (int i = 99999; i >= 0; --i) {
                if (list.pop_back() != i) drained_ok = false;
            }
            check::is_true("doubly: drained 100k from the back", drained_ok);
            check::is_true("doubly: empty after draining", list.empty());
        }

        {
            dsa::DoublyLinkedList list;
            for (int i = 1; i <= 5; ++i) list.push_back(i);

            list.reverse();

            check::equal("doubly: reverse forwards", list.to_vector(),
                         std::vector<int>({5, 4, 3, 2, 1}));
            check::equal("doubly: reverse backwards", list.to_vector_reversed(),
                         std::vector<int>({1, 2, 3, 4, 5}));
        }

        {
            // What the second pointer costs, measured rather than asserted in a
            // comment: one extra pointer per node, on every node, whether or not you
            // ever walk backwards. On 64-bit that is 16 bytes against 24.
            check::is_true("doubly: a node is bigger than a singly linked one",
                           sizeof(dsa::DoublyNode) > sizeof(dsa::SinglyNode));
            std::cout << "  note   sizeof(SinglyNode)=" << sizeof(dsa::SinglyNode)
                      << " sizeof(DoublyNode)=" << sizeof(dsa::DoublyNode) << "\n";
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
