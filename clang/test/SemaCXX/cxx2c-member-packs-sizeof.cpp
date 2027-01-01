// RUN: %clang_cc1 -std=c++2c -fsyntax-only -verify %s

template <typename... T>
struct Tuple {
  using ...types = T;
  T... elems;
  int x; // #x
  static constexpr T... sizes = T(sizeof(T));

  // In the current instantiation, the ellipsis is not needed.
  static constexpr unsigned a = sizeof...(Tuple::elems);
  static constexpr unsigned b = sizeof...(Tuple::...types);
  constexpr unsigned c() const { return sizeof...(this->elems); }
  constexpr unsigned d(const Tuple &o) const { return sizeof...(o.elems); }
  constexpr unsigned e() const { return sizeof...(this-> ...sizes); }
};
static_assert(Tuple<int, char>::a == 2);
static_assert(Tuple<int, char, long>::b == 3);
static_assert(Tuple<int>{}.c() == 1);
static_assert(Tuple<int, int>{}.d({}) == 2);
static_assert(Tuple<int, int, int>{}.e() == 3);

namespace Dependent {

template <typename V> constexpr unsigned elems() { return sizeof...(V::...elems); }
template <typename V> constexpr unsigned sizes() { return sizeof...(V::...sizes); }
template <typename V> constexpr unsigned types() { return sizeof...(V::...types); }
template <typename V> constexpr unsigned typenameTypes() {
  return sizeof...(typename V::...types);
}
template <typename V> constexpr unsigned object(const V &v) {
  return sizeof...(v. ...elems);
}
template <typename V> constexpr unsigned pointer(const V *p) {
  return sizeof...(p-> ...elems);
}
template <typename V> constexpr unsigned staticThroughObject(const V &v) {
  return sizeof...(v. ...sizes);
}

static_assert(elems<Tuple<int, char>>() == 2);
static_assert(elems<Tuple<>>() == 0);
static_assert(sizes<Tuple<int, char, short>>() == 3);
static_assert(types<Tuple<int>>() == 1);
static_assert(typenameTypes<Tuple<int, int>>() == 2);
static_assert(object(Tuple<int, char, long, short>{}) == 4);
constexpr Tuple<int, char> t{};
static_assert(pointer(&t) == 2);
static_assert(staticThroughObject(t) == 2);

// Not expanded by an enclosing pack expansion.
template <typename V, typename... U>
constexpr auto expanded(U... u) { return ((sizeof...(V::...elems) + u) + ...); }
static_assert(expanded<Tuple<int, char>>(1, 2) == 7);

template <typename V> constexpr auto lambda() {
  return [] { return sizeof...(V::...elems); }();
}
static_assert(lambda<Tuple<int, char, long>>() == 3);

template <typename V> constexpr auto genericLambda(const V &v) {
  return [](const auto &x) { return sizeof...(x. ...elems); }(v);
}
static_assert(genericLambda(Tuple<int, char, long>{}) == 3);

template <typename... T> constexpr auto local() {
  struct L {
    T... elems;
  };
  L l{};
  return sizeof...(l. ...elems);
}
static_assert(local<int, char>() == 2);

// A type without such a member pack is a substitution failure.
template <typename V>
concept HasElems = requires { requires (sizeof...(V::...elems) > 0); };
static_assert(HasElems<Tuple<int>>);
static_assert(!HasElems<Tuple<>>);
static_assert(!HasElems<int>);
static_assert(!HasElems<Tuple<int>[2]>);

template <typename V> constexpr auto sfinae(int) -> decltype(sizeof...(V::...elems)) { return 1; }
template <typename V> constexpr int sfinae(...) { return 2; }
static_assert(sfinae<Tuple<int>>(0) == 1);
static_assert(sfinae<int>(0) == 2);

// The satisfaction of a constraint depends on the class naming the pack.
template <typename V> concept Two = (sizeof...(V::...elems) == 2);
static_assert(Two<Tuple<int, char>>);
static_assert(!Two<Tuple<int>>);
static_assert(Two<Tuple<long, long>>);

// One class is known before the other.
template <typename V> struct Outer {
  template <typename W> static constexpr unsigned count() {
    return sizeof...(V::...elems) * 10 + sizeof...(W::...elems);
  }
  template <typename W>
  static auto array() -> char (*)[sizeof...(V::...elems) + sizeof...(W::...elems)];
};
static_assert(Outer<Tuple<int>>::count<Tuple<int, char>>() == 12);
static_assert(sizeof(*Outer<Tuple<int>>::array<Tuple<int, char>>()) == 3);

} // namespace Dependent

namespace NonDependent {

static_assert(sizeof...(Tuple<int, char>::sizes) == 2);
static_assert(sizeof...(Tuple<int, char>::types) == 2);
static_assert(sizeof...(Tuple<int, char>::...types) == 2);
static_assert(sizeof...(typename Tuple<int, char>::types) == 2);
static_assert(sizeof...(Tuple<int, char>::elems) == 2);
constexpr Tuple<int, char, long> t{};
static_assert(sizeof...(t.elems) == 3);
static_assert(sizeof...(t. ...elems) == 3);
static_assert(sizeof...(t.sizes) == 3);
static_assert(sizeof...(decltype(t)::...elems) == 3);

// Expanded packs found by unqualified lookup.
struct Derived : Tuple<int, char> {
  static constexpr auto types = sizeof...(Tuple::types);
  static constexpr auto elems = sizeof...(Tuple::elems);
  static constexpr auto sizes = sizeof...(Tuple::sizes);
};
static_assert(Derived::types == 2 && Derived::elems == 2 && Derived::sizes == 2);

struct Inherited : Tuple<int, char, long> {
  static constexpr auto n1 = sizeof...(types);
  static constexpr auto n2 = sizeof...(elems);
  static constexpr auto n3 = sizeof...(sizes);
};
static_assert(Inherited::n1 == 3);
static_assert(Inherited::n2 == 3);
static_assert(Inherited::n3 == 3);
int array[sizeof...(Tuple<int, char>::elems)];
static_assert(sizeof(array) == 2 * sizeof(int));

} // namespace NonDependent

namespace Errors {

template <typename V> constexpr unsigned noEllipsis() {
  return sizeof...(V::elems); // expected-error {{member pack 'elems' must be named with '::...'}}
}
template <typename V> constexpr unsigned noEllipsisObject(const V &v) {
  return sizeof...(v.elems); // expected-error {{member pack 'elems' must be named with '. ...'}}
}
template <typename V> constexpr unsigned noEllipsisPointer(const V *v) {
  return sizeof...(v->elems); // expected-error {{member pack 'elems' must be named with '-> ...'}}
}

template <typename... V> constexpr unsigned packOfPacks() {
  return sizeof...(V::...elems); // expected-error {{'sizeof...' of a member pack of a pack is not supported}}
}
template <typename... V> constexpr unsigned packOfPacksObject(const V &...v) {
  return sizeof...(v. ...elems); // expected-error {{'sizeof...' of a member pack of a pack is not supported}}
}

template <typename V> constexpr unsigned notAPack() {
  return sizeof...(V::...x); // expected-error {{'x' does not refer to the name of a parameter pack}}
}
template <typename V> constexpr unsigned notAPackObject(const V &v) {
  return sizeof...(v. ...x); // expected-error {{'x' is not a member pack}} \
                             // expected-note@#x {{declared here}}
}
template <typename V> constexpr unsigned noMember() {
  return sizeof...(V::...nope); // expected-error {{no member named 'nope' in 'Tuple<int>'}}
}
unsigned u1 = notAPack<Tuple<int>>(); // expected-note {{in instantiation of function template specialization 'Errors::notAPack<Tuple<int>>' requested here}}
unsigned u2 = notAPackObject(Tuple<int>{}); // expected-note {{in instantiation of function template specialization 'Errors::notAPackObject<Tuple<int>>' requested here}}
unsigned u3 = noMember<Tuple<int>>(); // expected-note {{in instantiation of function template specialization 'Errors::noMember<Tuple<int>>' requested here}}

unsigned n1 = sizeof...(Tuple<int>::x); // expected-error {{'x' does not refer to the name of a parameter pack}}
unsigned n2 = sizeof...(Tuple<int>::nope); // expected-error {{no member named 'nope' in 'Tuple<int>'}}
unsigned n3 = sizeof...(typename 1); // expected-error {{expected a qualified name after 'typename'}}
unsigned n4 = sizeof...(1 + 2); // expected-error {{'1 + 2' does not refer to the name of a parameter pack}}
constexpr Tuple<int> t{};
unsigned n5 = sizeof...(t.x); // expected-error {{'t.x' does not refer to the name of a parameter pack}}
unsigned n6 = sizeof...(t.elems...[0]); // expected-error {{'t.elems...[0]' does not refer to the name of a parameter pack}}

} // namespace Errors
