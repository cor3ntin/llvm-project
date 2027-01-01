// RUN: %clang_cc1 -fsyntax-only -verify -std=c++2c %s

template <typename T>
struct Wrapper;

template <typename... T>
struct Eat {
    static_assert(__is_same(T...[0], Wrapper<Wrapper<int>>));
    static_assert(__is_same(T...[1], Wrapper<Wrapper<double>>));
};

template <typename... T>
struct Test {
    using ...a =  Wrapper<T>;
    Eat<Wrapper<a>...> t;
};

Test<int, double> t;

template <typename... T>
struct S {
    using ...types = T;
};
template <typename... Ts>
struct e1 {
   using a = S<Ts...>::...types; // expected-error {{declaration type contains unexpanded parameter pack 'types'}}
   using b = S<Ts...>::...types::a; // expected-error {{declaration type contains unexpanded parameter pack 'types'}}
   using ...c = S<Ts...>::types; // expected-error {{'S<Ts...>::types' does not contain an unexpanded pack}}
   using ...d = S<Ts...>::types::a; // expected-error {{'S<Ts...>::types::a' does not contain an unexpanded pack}}
   S<Ts...>::...types e; // expected-error {{data member type contains unexpanded parameter pack 'types'}}
   S<Ts...>::...types::a f; // expected-error {{data member type contains unexpanded parameter pack 'types'}}
};

template <typename... Ts>
struct ok {
    using ...a = S<Ts...>::...types;
    using ...b = S<Ts...>::...types::a;
};

namespace InstantiateThroughDependentQualifier {
// Instantiating an alias pack reached through a dependent qualifier has to
// keep the qualifier on the selected expansion, which the type's source
// location is built with.
template <typename...> struct TypeList;
template <typename T> struct Inner { using a = T *; };

template <typename... Ts>
struct Through {
    using ...a = S<Ts...>::...types;
    using list = TypeList<a...>;
};
static_assert(__is_same(Through<int, long>::list, TypeList<int, long>));

template <typename... Ts>
struct ThroughTwice {
    using ...b = S<Ts...>::...types::a;
    using list = TypeList<b...>;
};
static_assert(__is_same(ThroughTwice<Inner<int>, Inner<char>>::list,
                        TypeList<int *, char *>));
} // namespace InstantiateThroughDependentQualifier

namespace DependentNNS {

template <typename...Ts>
struct S {
    using ... A = Ts;
};

template <typename T>
struct Inner {
    using type = T;
};

template <typename...Ts>
struct AAAA {
};

template <typename... T>
void f() {
    AAAA<typename S<T...>::...A::type...> t;
}

void test() {
    f<Inner<int>, Inner<long>, Inner<bool>, Inner<float>>();
}

}

namespace Chained {

template <typename...> struct List {};
template <typename T> struct W {};

// An alias pack whose pattern refers to another alias pack.
template <typename... T> struct Chain {
    using ...a = W<T>;
    using ...b = W<a>;
    List<b...> x;
};
Chain<int, char> c;

template <typename... T> struct Count {
    using ...a = W<T>;
    static constexpr int n = sizeof...(a);
};
static_assert(Count<int, char, long>::n == 3);

template <typename... T> struct Index {
    using ...a = W<T>;
    using first = a...[0];
};
static_assert(__is_same(Index<int, char>::first, W<int>));

// Alias packs are also allowed at block scope.
template <typename... T> void fn() {
    using ...a = W<T>;
    List<a...> x;
    (void)x;
}
void g() { fn<int, char>(); }

}

namespace ConstraintThroughDependentQualifier {
// A fold expanded constraint over `T::...name` is not satisfied when `T` has
// no such alias pack.
template <typename T> struct IsIntegral { static constexpr bool value = false; };
template <> struct IsIntegral<int> { static constexpr bool value = true; };
template <> struct IsIntegral<long> { static constexpr bool value = true; };

template <typename W>
  requires (IsIntegral<typename W::...types>::value && ...)
constexpr int f(W) { return 1; }
constexpr int f(...) { return 2; }

struct NoPack {};
static_assert(f(S<int, long>{}) == 1);
static_assert(f(S<int, float>{}) == 2);
static_assert(f(1.0) == 2);
static_assert(f(NoPack{}) == 2);

template <typename W>
concept AllIntegral = (IsIntegral<typename W::...types>::value && ...);
static_assert(AllIntegral<S<int, long>>);
static_assert(!AllIntegral<double>);
static_assert(!AllIntegral<NoPack>);
} // namespace ConstraintThroughDependentQualifier
