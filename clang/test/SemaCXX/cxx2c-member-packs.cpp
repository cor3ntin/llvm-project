// RUN: %clang_cc1 -std=c++2c -fsyntax-only -verify %s
// RUN: %clang_cc1 -std=c++23 -fsyntax-only -verify=cxx23 -DCXX23 %s

#ifdef CXX23

template <typename... T>
struct S {
  T... elems; // cxx23-error {{only function and template parameters can be parameter packs}} \
              // cxx23-error {{data member type contains unexpanded parameter pack 'T'}}
};

#else

template <typename...> struct TypeList;
template <unsigned... I> struct Indices {};

namespace Declaration {

template <typename... T>
struct S {
  T... elems;
  int after;
};

static_assert(sizeof(S<int, int>) == 3 * sizeof(int));
static_assert(sizeof(S<>) == sizeof(int));
static_assert(__builtin_offsetof(S<char, int>, after) == 2 * sizeof(int));

// The elements are laid out in order, and initialized in order.
constexpr S<int, long, short> s{1, 2, 3, 4};
static_assert(s.after == 4);

template <typename... T>
struct Empty {
  T... elems;
};
static_assert(__is_empty(Empty<>));

template <typename... T>
struct Errors {
  int... a;      // expected-error {{'int' does not contain an unexpanded pack}}
  static T... b; // expected-error {{only non-static data members can be member packs}} \
                 // expected-error {{declaration type contains unexpanded parameter pack 'T'}}
  T... c();      // expected-error {{only non-static data members can be member packs}} \
                 // expected-error {{declaration type contains unexpanded parameter pack 'T'}}
  T d;           // expected-error {{data member type contains unexpanded parameter pack 'T'}}
};

} // namespace Declaration

namespace Expansion {

template <typename... T>
struct Tuple {
  T... elems;

  constexpr Tuple(T... args) : elems(args)... {}

  static constexpr unsigned size = sizeof...(elems);

  constexpr auto sum() const { return (elems + ... + 0); }
  constexpr auto first() const { return elems...[0]; }
  constexpr auto last() const { return this->elems...[sizeof...(T) - 1]; }
  template <unsigned I> constexpr auto get() const { return elems...[I]; }

  template <typename F> constexpr auto apply(F f) const { return f(elems...); }

  constexpr bool operator==(const Tuple &Other) const {
    return ((elems == Other.elems) && ...);
  }

  template <unsigned... I>
  constexpr auto reverse(Indices<I...>) const {
    return Tuple<T...[sizeof...(T) - 1 - I]...>(
        elems...[sizeof...(T) - 1 - I]...);
  }
};

constexpr Tuple<int, long, short> t(1, 2, 3);
static_assert(Tuple<int, int>::size == 2);
static_assert(Tuple<>::size == 0);
static_assert(t.sum() == 6);
static_assert(t.first() == 1);
static_assert(t.last() == 3);
static_assert(t.get<1>() == 2);
static_assert(__is_same(decltype(t.get<1>()), long));
static_assert(t.apply([](auto... v) { return (v * ...); }) == 6);
static_assert(t == t);
static_assert(!(t == Tuple<int, long, short>(1, 2, 4)));

constexpr auto r = t.reverse(Indices<0, 1, 2>{});
static_assert(__is_same(decltype(r), const Tuple<short, long, int>));
static_assert(r.first() == 3 && r.last() == 1);

template <typename... T>
struct MemberwiseInit {
  T... elems;
  constexpr MemberwiseInit() : elems()... {}
  constexpr MemberwiseInit(int) : elems(42)... {}
  constexpr bool all(int V) const { return ((elems == V) && ...); }
};
static_assert(MemberwiseInit<int, long>().all(0));
static_assert(MemberwiseInit<int, long>(0).all(42));

// A default member initializer is expanded with the member pack.
template <typename... T>
struct DefaultInit {
  T... sizes = T(sizeof(T));
  T... zeros{};
  constexpr auto sum() const { return ((sizes + zeros) + ...); }
};
static_assert(DefaultInit<char, short, int>().sum() == 1 + 2 + 4);
static_assert(DefaultInit<char, short, int>{}.sum() == 1 + 2 + 4);

} // namespace Expansion

namespace Unexpanded {

template <typename... T>
struct S {
  T... elems;
  int x;

  void f() {
    elems; // expected-error {{expression contains unexpanded parameter pack 'elems'}}
  }
  S() : elems(0) {}   // expected-error {{initializer for member pack 'elems' must be a pack expansion}}
  S(int) : x(0)... {} // expected-error {{pack expansion for initialization of member 'x'}}
};

template <typename... T>
struct Mismatch {
  T... elems;
  template <typename... U>
  Mismatch(U... u) : elems(u)... {} // expected-error {{pack expansion contains parameter packs 'elems' and 'u' that have different lengths (2 vs. 1)}}
};
Mismatch<int, int> m(1); // expected-note {{in instantiation of function template specialization}}

template <typename... T>
struct OutOfBounds {
  T... elems;
  int f() { return elems...[2]; } // expected-error {{invalid index 2 for pack 'elems' of size 2}}
};
int oob = OutOfBounds<int, int>().f(); // expected-note {{in instantiation of member function}}

} // namespace Unexpanded

namespace AnonymousUnion {

template <typename... T>
struct Variant {
  union { T... alts; };
  unsigned index;

  template <unsigned I, typename U>
  constexpr Variant(Indices<I>, U Value) : index(I) {
    alts...[I] = Value;
  }

  static constexpr unsigned size = sizeof...(alts);

  template <unsigned I> constexpr auto get() const {
    return alts...[I]; // #variant-get
  }

  constexpr bool sameAddress() const {
    return ((static_cast<const void *>(&alts) ==
             static_cast<const void *>(this)) && ...);
  }
};

static_assert(Variant<char, int, double>::size == 3);
static_assert(sizeof(Variant<char, double>) == 2 * sizeof(double));

constexpr Variant<int, double> v(Indices<1>{}, 2.5);
static_assert(v.index == 1);
static_assert(v.get<1>() == 2.5);
static_assert(v.sameAddress());

// Outside of a template, the elements of the pack are known already.
static_assert(v.alts...[1] == 2.5);
static_assert(__is_same(decltype(v.alts...[0]), int));
static_assert(__is_same(decltype((v.alts...[0])), const int &));
constexpr double oob = v.alts...[2]; // expected-error {{invalid index 2 for pack 'v.alts' of size 2}}
void unexpanded() {
  v.alts; // expected-error {{expression contains unexpanded parameter pack 'alts'}}
}
constexpr double bad = v.get<0>(); // expected-error {{constexpr variable 'bad' must be initialized by a constant expression}} \
                                   // expected-note@#variant-get {{read of member 'alts...[0]' of union with active member 'alts...[1]' is not allowed in a constant expression}} \
                                   // expected-note {{in call to}}

} // namespace AnonymousUnion

namespace AliasPacks {

template <typename... T>
struct Pointers {
  using ...pointer = T *;
  pointer... ptrs;
};
static_assert(sizeof(Pointers<int, char, double>) == 3 * sizeof(void *));

template <typename... T>
struct Unique {
  using ...unique = __builtin_dedup_pack<T...>;
  unique... elems;
  static constexpr unsigned size = sizeof...(elems);
};
static_assert(Unique<int, char, int, char>::size == 2);
static_assert(sizeof(Unique<int, int, int>) == sizeof(int));

} // namespace AliasPacks

namespace Nested {

template <typename... T>
struct Outer {
  struct Inner {
    T... elems;
    constexpr auto sum() const { return (elems + ...); }
  };
  template <typename... U>
  struct Template {
    T... a;
    U... b;
    constexpr auto pairs() const { return ((a * b) + ...); }
  };
};
static_assert(Outer<int, int>::Inner{1, 2}.sum() == 3);
static_assert(Outer<int, int>::Template<int, int>{1, 2, 3, 4}.pairs() ==
              1 * 3 + 2 * 4);

template <typename... T>
constexpr auto local(T... args) {
  struct L {
    T... elems;
    constexpr auto sum() const { return (elems + ...); }
  };
  return L{args...}.sum();
}
static_assert(local(1, 2, 3) == 6);

// The local class is instantiated a first time with the enclosing function,
// which expands the member pack, then again with the call operator.
template <typename... T>
constexpr auto inGenericLambda(T... args) {
  return [=](auto scale) {
    struct L {
      T... elems;
      decltype(scale) factor;
      constexpr auto sum() const { return ((elems * factor) + ...); }
    };
    return L{args..., scale}.sum();
  }(10);
}
static_assert(inGenericLambda(1, 2, 3) == 60);

} // namespace Nested

#endif
