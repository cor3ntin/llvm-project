// RUN: %clang_cc1 -std=c++2c -fsyntax-only -verify %s

template <typename...> struct TypeList {};

namespace Declaration {

template <typename... T>
struct S {
  static constexpr T... sizes = T(sizeof(T));
  static constexpr T... zeros{};
  static inline T... mutableZeros{}; // #mutable-zeros
  static T... declared;

  static constexpr unsigned count = sizeof...(sizes);
  static constexpr auto sum() { return (sizes + ... + 0); }
  template <unsigned I> static constexpr auto get() { return sizes...[I]; }
  constexpr auto sumThroughThis() const { return (this->sizes + ... + 0); }
  static constexpr bool allZero() { return ((zeros == 0) && ...); }
  static constexpr auto types() { return TypeList<decltype(sizes)...>{}; }
};

static_assert(S<char, short, int>::count == 3);
static_assert(S<>::count == 0);
static_assert(S<char, short, int>::sum() == 1 + 2 + 4);
static_assert(S<>::sum() == 0);
static_assert(S<char, long>::get<1>() == sizeof(long));
static_assert(S<char, short>{}.sumThroughThis() == 3);
static_assert(S<int, double>::allZero());
static_assert(__is_same(decltype(S<char, int>::types()),
                        TypeList<const char, const int>));

// Outside of a template, the elements of the pack are known already.
static_assert(S<char, short>::sizes...[1] == 2);
constexpr S<char, int> s{};
static_assert(s.sizes...[1] == 4);
static_assert(__is_same(decltype(S<char, int>::sizes...[0]), const char));
constexpr int oob = S<char, int>::sizes...[2]; // expected-error {{invalid index 2 for pack 'S<char, int>::sizes' of size 2}}

// The elements are distinct variables, named after their position.
static_assert(&S<int, int>::mutableZeros...[0] !=
              &S<int, int>::mutableZeros...[1]);
constexpr int notConstant = S<int>::mutableZeros...[0]; // expected-error {{constexpr variable 'notConstant' must be initialized by a constant expression}} \
                                                        // expected-note {{read of non-const variable 'mutableZeros...[0]' is not allowed in a constant expression}} \
                                                        // expected-note@#mutable-zeros {{declared here}}

} // namespace Declaration

namespace OutOfLine {

template <typename... T>
struct S {
  static const T... vals;
  static T... muts;
  static int notAPack; // #not-a-pack
  static constexpr int sum();
  static constexpr unsigned count();
};

template <typename... T> const T... S<T...>::vals = T(sizeof(T)); // #vals-def
template <typename... T> T... S<T...>::muts{};
template <typename... T> constexpr int S<T...>::sum() { return (vals + ... + 0); }
template <typename... T> constexpr unsigned S<T...>::count() { return sizeof...(vals); }

static_assert(S<char, int>::vals...[0] == 1);
static_assert(S<char, int>::vals...[1] == 4);
static_assert(S<char, int>::sum() == 5);
static_assert(S<char, short, int>::count() == 3);
static_assert(&S<int, int>::muts...[0] != &S<int, int>::muts...[1]);

template <typename... T> int... S<T...>::vals = 0; // expected-error {{'int' does not contain an unexpanded pack}} \
                                                   // expected-error {{redefinition of 'vals' with a different type: 'int' vs 'const T...'}} \
                                                   // expected-note@#vals-def {{previous definition is here}}
template <typename... T> T S<T...>::muts = 0; // expected-error {{declaration type contains unexpanded parameter pack 'T'}}
template <typename... T> T... S<T...>::notAPack; // expected-error {{redefinition of 'notAPack' with a different type: 'T...' vs 'int'}} \
                                                 // expected-note@#not-a-pack {{previous declaration is here}}
template <typename... T> T... notAMember; // expected-error {{only function and template parameters can be parameter packs}} \
                                          // expected-error {{declaration type contains unexpanded parameter pack 'T'}}

} // namespace OutOfLine

namespace Errors {

template <typename... T>
struct E {
  static int... a;         // expected-error {{'int' does not contain an unexpanded pack}}
  typedef T... b;          // expected-error {{only data members can be member packs}} \
                           // expected-error {{declaration type contains unexpanded parameter pack 'T'}}
  static T... c() { return {}; } // expected-error {{only data members can be member packs}} \
                                 // expected-error {{declaration type contains unexpanded parameter pack 'T'}}
  template <typename U>
  static constexpr T... d = T(); // expected-error {{a variable template cannot be a member pack}} \
                                 // expected-error {{declaration type contains unexpanded parameter pack 'T'}}
};

template <typename... T>
struct Unexpanded {
  static constexpr T... vals = T();
  static int f() {
    return vals; // expected-error {{expression contains unexpanded parameter pack 'vals'}}
  }
};

void outside() {
  Declaration::S<int>::sizes; // expected-error {{expression contains unexpanded parameter pack 'sizes'}}
}

} // namespace Errors
