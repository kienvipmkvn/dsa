// C++ special member functions -- a runnable tour  [notes]
//
// Not a catalogue item. This is a scratch program for the constructor / copy /
// destructor machinery that cpp\01-arrays\dynamic-array.hpp depends on, using
// classes small enough that nothing else gets in the way.
//
// The special members, all of which the compiler writes for you if you stay
// quiet, and all of which you can suppress with `= delete`:
//
//   Tracer()                        default constructor -- takes no arguments
//   Tracer(const Tracer &)          copy constructor    -- build a NEW object from an old one
//   Tracer &operator=(const T &)    copy assignment     -- overwrite an EXISTING object
//   ~Tracer()                       destructor          -- runs at the closing brace
//   (+ the two move members, C++11 -- see the note at the bottom)
//
// Build and run, from cpp\ :
//   clang++ -std=c++20 -Wall -Wextra notes\special-members.cpp -o sm.exe; .\sm.exe
//
// Expected output is written beside the code that produces it, so the file still
// reads without a compiler to hand. Addresses differ per run.

#include <cstddef>
#include <iostream>
#include <string>
#include <utility>

// ---------------------------------------------------------------------------
// 1. Which one actually runs?
// ---------------------------------------------------------------------------
// Every object gets a serial number at construction, so the output can tell two
// objects apart even when they hold the same value. Read `a#2` as "the object
// holding the value a, serial number 2".

class Tracer {
public:
    // An ordinary constructor. `explicit` stops the compiler from silently turning
    // a std::string into a Tracer behind your back.
    explicit Tracer(std::string name) : id_(++next_id_), name_(std::move(name)) {
        std::cout << "  ctor          " << tag() << "\n";
    }

    // COPY CONSTRUCTOR. A new object is being built, so it gets its own serial. It
    // takes the value from `other`, which is const because copying must not disturb
    // the source, and a reference because copying by value would need... a copy.
    Tracer(const Tracer &other) : id_(++next_id_), name_(other.name_) {
        std::cout << "  copy ctor     " << tag() << "  <- " << other.tag() << "\n";
    }

    // COPY ASSIGNMENT. This object already exists and keeps its serial -- only the
    // value is replaced. Returning *this by reference is what makes `a = b = c` work.
    Tracer &operator=(const Tracer &other) {
        std::cout << "  copy assign   " << tag() << "  <- " << other.tag() << "\n";
        name_ = other.name_;
        return *this;
    }

    // DESTRUCTOR. Never called by you -- the compiler emits the call at the end of
    // the enclosing scope. This is the deterministic Dispose() you never had to ask
    // for, and it is why C++ has no `using` statement.
    ~Tracer() {
        std::cout << "  dtor          " << tag() << "\n";
    }

    std::string tag() const { return name_ + "#" + std::to_string(id_); }

private:
    inline static int next_id_ = 0;   // shared by all Tracers, like a C# static field
    int id_;
    std::string name_;
};

// Taking the parameter BY VALUE constructs a copy for the duration of the call.
void take_by_value(Tracer t) {
    std::cout << "    inside take_by_value(" << t.tag() << ")\n";
}

// Taking it BY REFERENCE constructs nothing at all. This is the default you want.
void take_by_reference(const Tracer &t) {
    std::cout << "    inside take_by_reference(" << t.tag() << ")\n";
}

// ---------------------------------------------------------------------------
// 2. Why the compiler's free copy is a trap for a class that owns memory
// ---------------------------------------------------------------------------

class ShallowBuffer {
public:
    explicit ShallowBuffer(int value) : data_(new int(value)) {}

    // No copy constructor and no copy assignment are declared, so the compiler
    // writes both, and its version copies each member in turn -- which for `data_`
    // means copying the POINTER, not what it points at.
    //
    // This destructor deliberately leaks rather than releasing the buffer, purely
    // so the demo survives to section 3. Put the delete back...
    //
    //     ~ShallowBuffer() { delete data_; }
    //
    // ...and the closing brace down in main() runs it twice on one address: a
    // double free, which is heap corruption, not an exception you can catch.
    ~ShallowBuffer() {}

    int value() const { return *data_; }
    void set(int v) { *data_ = v; }
    const void *address() const { return data_; }

private:
    int *data_;   // allocated with `new int(...)`, so it pairs with plain `delete`
};

// ---------------------------------------------------------------------------
// 3. The rule of three: destructor + copy constructor + copy assignment
// ---------------------------------------------------------------------------
// Needing any one of the three means the class owns a resource, which means it
// needs all three. This one owns an array, so it pairs `new int[n]` with
// `delete[]` -- exactly like DynamicArray.

class DeepBuffer {
public:
    DeepBuffer(std::size_t size, int fill) : data_(new int[size]), size_(size) {
        for (std::size_t i = 0; i < size_; ++i) data_[i] = fill;
    }

    // 1/3 -- COPY CONSTRUCTOR: allocate a buffer of our own, then copy the contents
    // across. There is nothing to clean up first: this object is being born, so it
    // owns nothing yet.
    DeepBuffer(const DeepBuffer &other) : data_(new int[other.size_]), size_(other.size_) {
        for (std::size_t i = 0; i < size_; ++i) data_[i] = other.data_[i];
        std::cout << "  deep copy ctor    " << size_ << " ints at " << data_ << "\n";
    }

    // 2/3 -- COPY ASSIGNMENT: the harder one, because this object already owns a
    // buffer that has to be released, and the two sizes need not match.
    DeepBuffer &operator=(const DeepBuffer &other) {
        std::cout << "  deep copy assign\n";

        // Self-assignment guard. Without it, `x = x` would delete[] the buffer on
        // the line below and then copy out of the memory it had just freed.
        if (this == &other) {
            std::cout << "    (self-assignment -- nothing to do)\n";
            return *this;
        }

        // Allocate and copy BEFORE releasing the old buffer. If `new` throws, this
        // object is still intact; free first and a throw would leave it holding a
        // dangling pointer.
        int *fresh = new int[other.size_];
        for (std::size_t i = 0; i < other.size_; ++i) fresh[i] = other.data_[i];

        delete[] data_;
        data_ = fresh;
        size_ = other.size_;
        return *this;
    }

    // 3/3 -- DESTRUCTOR.
    ~DeepBuffer() { delete[] data_; }

    int &operator[](std::size_t index) { return data_[index]; }
    std::size_t size() const { return size_; }
    const void *address() const { return data_; }

private:
    int *data_;
    std::size_t size_;
};

// ---------------------------------------------------------------------------
// 4. = delete and = default
// ---------------------------------------------------------------------------

class NonCopyable {
public:
    // Declaring ANY constructor -- and the copy constructor below is one -- stops
    // the compiler supplying a default constructor. `= default` asks for the
    // standard one back, rather than writing an empty body by hand.
    NonCopyable() = default;

    // `= delete` means "this function exists, and calling it is a compile error".
    // Deleting beats leaving it undeclared: undeclared means the compiler quietly
    // writes a shallow one, which is the section-2 bug all over again.
    NonCopyable(const NonCopyable &) = delete;
    NonCopyable &operator=(const NonCopyable &) = delete;

    void set(int v) { value_ = v; }
    int value() const { return value_; }

private:
    int value_ = 0;
};

int main() {
    std::cout << "-- 1. which special member runs? --\n";
    {
        Tracer a("a");          // -> ctor          a#1
        Tracer b = a;           // -> copy ctor     a#2  <- a#1
                                //    COPY CONSTRUCTOR, not assignment: b is being
                                //    created here. The `=` is initialisation.
        Tracer c("c");          // -> ctor          c#3
        c = a;                  // -> copy assign   c#3  <- a#1
                                //    COPY ASSIGNMENT: c already existed. It keeps
                                //    serial 3 but now holds the value "a".
        take_by_value(a);       // -> copy ctor     a#4  <- a#1
                                //      inside take_by_value(a#4)
                                //    -> dtor       a#4        (the parameter dies)
        take_by_reference(a);   // ->   inside take_by_reference(a#1)   -- no copy
    }
    // Leaving the scope destroys a, b and c in REVERSE order of construction:
    // -> dtor          a#3     (this is c, holding a's value since the assignment)
    // -> dtor          a#2     (this is b)
    // -> dtor          a#1     (this is a)

    std::cout << "\n-- 2. the compiler's copy is shallow --\n";
    {
        ShallowBuffer original(10);
        ShallowBuffer copy = original;   // compiler-written copy ctor: copies the pointer

        std::cout << "  original points at " << original.address() << "\n";
        std::cout << "  copy     points at " << copy.address() << "  <- the same address\n";

        copy.set(99);
        std::cout << "  after copy.set(99), original.value() == " << original.value()
                  << "  <- the copy was never independent\n";
    }

    std::cout << "\n-- 3. the rule of three --\n";
    {
        DeepBuffer original(3, 10);
        DeepBuffer copy = original;      // -> deep copy ctor    3 ints at 0x...

        copy[0] = 99;
        std::cout << "  original[0] == " << original[0] << ",  copy[0] == " << copy[0]
                  << "  <- independent\n";
        std::cout << "  and different addresses: " << original.address() << " vs "
                  << copy.address() << "\n";

        DeepBuffer other(5, 7);
        other = original;                // -> deep copy assign
        std::cout << "  after other = original, other.size() == " << other.size()
                  << "  <- its own 5 ints were freed first\n";

        // Self-assignment rarely looks this obvious in real code -- it arrives
        // through a reference or a pointer, which is exactly why the guard earns
        // its keep.
        DeepBuffer &alias = other;
        other = alias;                   // -> deep copy assign
                                         //      (self-assignment -- nothing to do)
        std::cout << "  after other = alias, other[0] == " << other[0]
                  << "  <- survived\n";
    }
    // -> all three destructors run here, each releasing its own buffer. No leak,
    //    no double free.

    std::cout << "\n-- 4. = delete --\n";
    {
        NonCopyable a;
        a.set(5);

        NonCopyable &alias = a;          // a reference costs nothing and copies nothing
        std::cout << "  alias.value() == " << alias.value() << "\n";

        // Every one of these is a compile error, by design. Uncomment to meet them:
        //
        //   NonCopyable b = a;    error: call to deleted constructor of 'NonCopyable'
        //   NonCopyable c(a);     error: call to deleted constructor of 'NonCopyable'
        //   a = alias;            error: overload resolution selected deleted operator '='
        //
        // The same two lines sit in dynamic-array.hpp. They are why a DynamicArray
        // cannot be passed by value, returned by value, or stored in a std::vector
        // until the rule of three is implemented properly -- and why the test file
        // captures with [&a] rather than [a].
    }

    return 0;
}

// ---------------------------------------------------------------------------
// Where this goes next: the rule of five
// ---------------------------------------------------------------------------
// C++11 added two more special members, the move constructor and move assignment
// operator, which take `DeepBuffer &&` rather than `const DeepBuffer &`. They run
// when the source is a temporary about to be destroyed anyway, so instead of
// allocating and copying they simply steal the pointer and leave the source holding
// nullptr -- O(1) instead of O(n). That is why returning a std::vector by value is
// cheap. A class that manages a resource ideally declares all five: the three here
// make it correct, the other two make it fast.
//
// C# comparison for the whole file: none of this exists there. Assignment copies a
// reference, there is no copy constructor unless you write one by hand, there is no
// operator= to overload at all, and the GC replaces the destructor -- which is why
// C# needs IDisposable and `using`, while C++ gets deterministic cleanup for free.
