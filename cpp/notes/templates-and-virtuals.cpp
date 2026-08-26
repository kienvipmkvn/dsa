// C++ templates and virtual functions -- a runnable tour  [notes]
//
// Not a catalogue item. This is the sequel to cpp\notes\special-members.cpp: the
// machinery cpp\02-linked-lists\linked-list-base.hpp depends on, in classes small
// enough that nothing else gets in the way.
//
// DynamicArray needed none of this -- one class, no inheritance, no type parameters.
// The linked lists need all of it, because two structures share one implementation.
// The five things to take away, all of which differ from C#:
//
//   template <typename T> class Box     a class TEMPLATE. Not a class -- a recipe.
//   virtual std::string name() const    a virtual function. In C++, NON-virtual is
//                                       the default, which is the opposite of C#.
//   virtual double area() const = 0     "pure virtual": no body, subclass must
//                                       supply one, class becomes abstract.
//   virtual ~Base() = default           virtual destructor. Skip it and deleting
//                                       through a base pointer leaks.
//   this->count_                        required to reach a base member when the
//                                       base depends on a template parameter.
//
// Build and run, from cpp\ :
//   clang++ -std=c++20 -Wall -Wextra notes\templates-and-virtuals.cpp -o tv.exe; .\tv.exe
//
// Expected output is written beside the code that produces it, so the file still
// reads without a compiler to hand.

#include <cstddef>
#include <iostream>
#include <list>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 1. A class template is a recipe, not a class
// ---------------------------------------------------------------------------
// `Box` on its own is not a type and has no size. `Box<int>` is a type: the compiler
// stamps out a fresh copy of the class body with T replaced by int, and another one
// for Box<std::string>. Two separate classes, generated on demand.
//
// C# generics are the other design: List<T> is compiled ONCE into IL that works for
// any reference type, and the JIT specialises only value types. Consequences worth
// knowing:
//
//   * A template must live in a header. There is nothing to compile until you use
//     it, so the definition has to be visible at the point of use -- which is why
//     every .hpp in this repo holds complete method bodies and there are no .cpp
//     files to pair with them.
//   * A template imposes no constraints unless you ask for them. `where T : IFoo`
//     has no equivalent by default: T just has to support whatever the body does,
//     checked when you instantiate. That is "duck typing at compile time".
//   * Errors therefore point INSIDE the template, at the line that used the missing
//     member, not at your call. C++20 concepts exist to move the error back to the
//     call site; see the end of section 2.

template <typename T>
class Box {
public:
    explicit Box(T value) : value_(std::move(value)) {}

    const T &get() const { return value_; }

    void describe(const std::string &label) const {
        std::cout << "  " << label << " holds " << value_ << "   sizeof(Box) == " << sizeof(Box<T>)
                  << "\n";
    }

private:
    T value_;
};

// ---------------------------------------------------------------------------
// 2. Function templates: why the shared test suite needs no interface
// ---------------------------------------------------------------------------
// The type parameter is deduced from the argument, so calls look like ordinary
// calls. This one accepts anything you can walk with a range-for -- vector, list,
// std::array, a raw array -- without those types sharing a base class or an
// interface. There is no IEnumerable here, and none is needed.
//
// That is exactly what cpp\02-linked-lists\linked-list-contract.hpp relies on: the
// C# version of the shared suite had to declare `ILinkedList` first so the test base
// could name the type it was testing; the C++ version just uses push_back and at()
// and works with whatever it is handed.

template <typename ContainerT>
void print_all(const std::string &label, const ContainerT &values) {
    std::cout << "  " << label << ":";
    // `auto` is the type the compiler works out for you; `const auto &` avoids
    // copying each element. Range-for is C#'s foreach.
    for (const auto &value : values) {
        std::cout << " " << value;
    }
    std::cout << "\n";
}

// ---------------------------------------------------------------------------
// 3. Virtual functions: the default is the opposite of C#
// ---------------------------------------------------------------------------
// In C# every method call goes through the object's actual runtime type unless the
// method is non-virtual, and `new` is needed to hide one. In C++ a call is resolved
// from the STATIC type of the expression -- what the pointer or reference is
// declared as -- unless the function is `virtual`. Non-virtual is free (often
// inlined); virtual costs one indirection through a per-class table.

class Animal {
public:
    virtual ~Animal() = default;

    // Non-virtual. A derived class can declare a function with the same name, but
    // that HIDES this one rather than overriding it: which body runs is decided at
    // compile time from the type of the expression.
    std::string plain_name() const { return "Animal"; }

    // Virtual. Now the object decides.
    virtual std::string name() const { return "Animal"; }
};

class Dog : public Animal {
public:
    std::string plain_name() const { return "Dog"; }

    // `override` is not required, but it makes the compiler check that a base
    // virtual with this exact signature exists. Drop a `const` by accident and you
    // silently get a NEW function instead of an override -- `override` turns that
    // into an error. Always write it.
    std::string name() const override { return "Dog"; }
};

// ---------------------------------------------------------------------------
// 4. Pure virtual, abstract classes, and the template-method pattern
// ---------------------------------------------------------------------------
// `= 0` means "no body here, and this class cannot be instantiated". It is C#'s
// `abstract`. The pattern below -- a non-virtual public method in the base that
// calls pure virtual ones the subclass supplies -- is exactly how LinkedListBase
// works: insert_at is written once, link_after is per-list.

class Shape {
public:
    virtual ~Shape() = default;

    virtual std::string name() const = 0;
    virtual double area() const = 0;

    // Not virtual, and does not need to be: the parts that vary are already virtual.
    std::string describe() const {
        return name() + " with area " + std::to_string(static_cast<int>(area()));
    }
};

class Square final : public Shape {
public:
    explicit Square(double side) : side_(side) {}

    std::string name() const override { return "square"; }
    double area() const override { return side_ * side_; }

private:
    double side_;
};

class Rectangle final : public Shape {
public:
    Rectangle(double width, double height) : width_(width), height_(height) {}

    std::string name() const override { return "rectangle"; }
    double area() const override { return width_ * height_; }

private:
    double width_;
    double height_;
};

// ---------------------------------------------------------------------------
// 5. Virtual destructors
// ---------------------------------------------------------------------------
// Destroying an object through a pointer to its base runs only the base destructor
// unless that destructor is virtual. Every member the derived class added is then
// never destroyed -- for a std::string member, that is a leak.

class LeakyBase {
public:
    ~LeakyBase() { std::cout << "    ~LeakyBase\n"; } // NOT virtual
    virtual std::string tag() const { return "leaky"; }
};

class LeakyDerived final : public LeakyBase {
public:
    ~LeakyDerived() { std::cout << "    ~LeakyDerived\n"; }
    std::string tag() const override { return "leaky-derived"; }
};

class CleanBase {
public:
    virtual ~CleanBase() { std::cout << "    ~CleanBase\n"; }
    virtual std::string tag() const { return "clean"; }
};

class CleanDerived final : public CleanBase {
public:
    ~CleanDerived() override { std::cout << "    ~CleanDerived\n"; }
    std::string tag() const override { return "clean-derived"; }
};

// ---------------------------------------------------------------------------
// 6. Reaching a base member when the base depends on a template parameter
// ---------------------------------------------------------------------------
// This is the one that ambushes people. When a class template derives from a base
// that mentions its template parameter, the compiler cannot look inside that base
// while parsing the derived body -- it does not yet know which base it will be. So
// unqualified `count_` is not found, and you have to write `this->count_` (or
// `using CounterBase<T>::count_;` once at the top).

template <typename T>
class CounterBase {
public:
    virtual ~CounterBase() = default;

    void bump() { ++count_; }
    int count() const { return count_; }

protected:
    int count_ = 0;
};

// Derived is ITSELF a template, so its base is "dependent" -> this-> required.
template <typename T>
class DependentCounter : public CounterBase<T> {
public:
    void bump_twice() {
        // Writing `bump(); bump();` here is:
        //   error: use of undeclared identifier 'bump'
        this->bump();
        this->bump();
    }

    int doubled() const { return this->count_ * 2; }
};

// Derived is a plain class, so the base is a concrete type the compiler can look
// inside immediately -> no this-> needed. This is the case in the repo:
// SinglyLinkedList is not a template, it derives from LinkedListBase<SinglyNode>,
// so its methods say `head_` and not `this->head_`.
class ConcreteCounter final : public CounterBase<int> {
public:
    void bump_twice() {
        bump();
        bump();
    }
};

// ---------------------------------------------------------------------------
// 7. A constant that belongs to the class
// ---------------------------------------------------------------------------
// `static` means one per class rather than one per object; `constexpr` means it is
// known at compile time and needs no storage or definition elsewhere. This is how
// index_of reports "not found": size_t is unsigned, so there is no -1 to return, and
// the convention -- borrowed from std::string::npos -- is the largest value there is.

struct Finder {
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    static std::size_t find(const std::vector<int> &values, int wanted) {
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (values[i] == wanted) return i;
        }
        return npos;
    }
};

int main() {
    std::cout << "-- 1. one template, two stamped-out classes --\n";
    {
        Box<int> number(7);
        Box<std::string> text(std::string("hello"));

        number.describe("Box<int>");         // -> Box<int> holds 7   sizeof(Box) == 4
        text.describe("Box<std::string>");   // -> Box<std::string> holds hello   sizeof(Box) == 24

        // Box<int> and Box<std::string> are unrelated types. This does not compile:
        //
        //   Box<int> copy = text;   error: no viable conversion from 'Box<std::string>'
        //                                  to 'Box<int>'
        //
        // Nor does Box<Animal>, because describe() streams value_ and Animal has no
        // operator<<. The error appears on the `std::cout << value_` line INSIDE Box,
        // not on the line where you wrote Box<Animal> -- the price of duck typing.
        std::cout << "  number.get() + 1 == " << number.get() + 1 << "\n";  // -> 8
    }

    std::cout << "\n-- 2. one function template, three unrelated containers --\n";
    {
        const std::vector<int> as_vector{1, 2, 3};
        const std::list<int> as_list{4, 5, 6};
        const int as_array[] = {7, 8, 9};

        print_all("vector", as_vector);  // -> vector: 1 2 3
        print_all("list", as_list);      // -> list: 4 5 6
        print_all("array", as_array);    // -> array: 7 8 9

        // Nothing above shares a base class or an interface. The template asked only
        // for something a range-for can walk, and each type was checked separately
        // when the compiler stamped out that version of print_all.
        //
        // C++20 can state that requirement up front, so a bad call fails at the CALL
        // rather than inside the body:
        //
        //   template <std::ranges::range ContainerT>
        //   void print_all(const std::string &label, const ContainerT &values);
        //
        // That is the nearest thing C++ has to C#'s `where T : ...`.
    }

    std::cout << "\n-- 3. virtual vs non-virtual through a base reference --\n";
    {
        Dog dog;
        Animal &as_animal = dog;   // one object, seen through a base reference

        std::cout << "  dog.plain_name()        == " << dog.plain_name() << "\n";
        std::cout << "  as_animal.plain_name()  == " << as_animal.plain_name()
                  << "   <- non-virtual: decided by the reference's type\n";
        std::cout << "  as_animal.name()        == " << as_animal.name()
                  << "   <- virtual: decided by the object\n";
        // -> Dog / Animal / Dog
        //
        // In C# all three would print Dog. Forgetting `virtual` in C++ does not
        // produce an error, only the wrong answer, which is why every hook in
        // linked-list-base.hpp is spelled out as virtual or pure virtual.
    }

    std::cout << "\n-- 4. abstract base, shared algorithm --\n";
    {
        // Shape s;   error: variable type 'Shape' is an abstract class
        Square square(3);
        Rectangle rectangle(2, 5);

        const Shape *shapes[] = {&square, &rectangle};
        for (const Shape *shape : shapes) {
            std::cout << "  " << shape->describe() << "\n";
        }
        // -> square with area 9
        // -> rectangle with area 10
        //
        // describe() is written once in the base and calls two functions that do not
        // exist there. That is the whole design of LinkedListBase: insert_at,
        // remove_at and clear are shared, link_after and unlink_after are not.
    }

    std::cout << "\n-- 5. what a missing `virtual ~` costs --\n";
    {
        CleanBase *clean = new CleanDerived();
        std::cout << "  deleting a CleanDerived through CleanBase*:\n";
        delete clean;
        // ->     ~CleanDerived
        // ->     ~CleanBase        both run, innermost first

        LeakyBase *leaky = new LeakyDerived();
        std::cout << "  deleting a LeakyDerived through LeakyBase*:\n";
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdelete-non-virtual-dtor"
        // Without the pragma, clang says:
        //   warning: delete called on non-final 'LeakyBase' that has virtual
        //            functions but non-virtual destructor
        //            [-Wdelete-non-abstract-non-virtual-dtor]
        // Suppressed here only so the demo can show what actually happens. Never
        // suppress it in real code -- the warning is right, and it is the one
        // diagnostic that catches this bug for you.
        delete leaky;
#pragma clang diagnostic pop
        // ->     ~LeakyBase        and that is all. ~LeakyDerived never ran.
        //
        // With only ints involved nothing visibly breaks. Add a std::string or an
        // owned buffer to the derived class and it leaks on every delete. This is
        // why LinkedListBase declares `virtual ~LinkedListBase()`.
    }

    std::cout << "\n-- 6. this-> in a template derived from a dependent base --\n";
    {
        DependentCounter<int> dependent;
        dependent.bump_twice();
        std::cout << "  DependentCounter: count == " << dependent.count()
                  << ", doubled == " << dependent.doubled() << "\n";
        // -> count == 2, doubled == 4

        ConcreteCounter concrete;
        concrete.bump_twice();
        std::cout << "  ConcreteCounter:  count == " << concrete.count()
                  << "   <- same code, no this-> needed\n";
        // -> count == 2
    }

    std::cout << "\n-- 7. static constexpr npos --\n";
    {
        const std::vector<int> values{10, 20, 30};
        std::cout << "  find(20) == " << Finder::find(values, 20) << "\n";  // -> 1
        std::cout << "  find(99) == "
                  << (Finder::find(values, 99) == Finder::npos ? "npos" : "?") << "\n";
        std::cout << "  npos     == " << Finder::npos << "\n";
        // -> npos == 18446744073709551615, i.e. every bit set, i.e. -1 reinterpreted
        //    as unsigned. Comparing against it is exact; comparing < 0 never is.
    }

    return 0;
}

// ---------------------------------------------------------------------------
// Where each piece shows up in the linked lists
// ---------------------------------------------------------------------------
//   template <typename NodeT> class LinkedListBase      section 1: one body, stamped
//                                                       out for SinglyNode and again
//                                                       for DoublyNode, so no cast is
//                                                       ever needed to walk the chain
//   template <typename ListT, typename MatchFn>         section 2: contract::run,
//                                                       which needs no ILinkedList
//   virtual void link_after(...) = 0                    sections 3 and 4: the steps
//                                                       that genuinely differ
//   virtual ~LinkedListBase()                           section 5
//   head_ (not this->head_) in SinglyLinkedList         section 6: the derived class
//                                                       is concrete, so the base is
//                                                       not dependent
//   static constexpr std::size_t npos                   section 7
//
// One thing deliberately NOT used here: std::unique_ptr. A linked list written with
// unique_ptr<Node> is the modern-C++ answer and never leaks, but it hides the exact
// pointer moves this exercise is about. Write it with raw new/delete first, then
// rewrite it with unique_ptr as a follow-up -- the diff is the lesson.
