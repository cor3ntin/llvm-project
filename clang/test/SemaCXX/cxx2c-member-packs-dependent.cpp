// RUN: %clang_cc1 -std=c++2c -fsyntax-only -verify %s

// The member pack of an object whose type is dependent, but not the current
// instantiation, is named `obj. ...name`, and a static data member pack of a
// dependent class `T::...name`.

template <typename...> struct TypeList {};

template <typename... T>
struct Tuple {
  T... elems;
  int x; // #tuple-x
  static constexpr T... sizes = T(sizeof(T));
  static constexpr int y = 0;
};

namespace ObjectAccess {

template <typename V>
constexpr auto sum(const V &v) {
  return (v. ...elems + ... + 0);
}
static_assert(sum(Tuple<int, long, short>{1, 2, 3}) == 6);
static_assert(sum(Tuple<>{}) == 0);

template <unsigned I, typename V>
constexpr auto get(const V &v) {
  return v. ...elems...[I];
}
static_assert(get<1>(Tuple<int, long>{1, 2}) == 2);
static_assert(__is_same(decltype(get<1>(Tuple<int, long>{})), long));

template <typename V>
constexpr auto sumThroughPointer(const V *v) {
  return (v-> ...elems + ...);
}
constexpr Tuple<int, int> t{3, 4};
static_assert(sumThroughPointer(&t) == 7);

template <typename V>
using ElemTypes = TypeList<decltype(V{}. ...elems)...>;
static_assert(__is_same(ElemTypes<Tuple<int, char>>, TypeList<int, char>));

template <typename V, typename... U>
constexpr auto dot(const V &v, U... u) {
  return ((v. ...elems * u) + ...);
}
static_assert(dot(Tuple<int, int>{1, 2}, 3, 4) == 1 * 3 + 2 * 4);

// A static data member pack, through an object.
template <typename V>
constexpr auto sumSizes(const V &v) {
  return (v. ...sizes + ...);
}
static_assert(sumSizes(Tuple<char, short>{}) == 3);

// The object may be of a local class type.
template <typename... T>
constexpr auto local(T... args) {
  struct L {
    T... elems;
  };
  L l{args...};
  return (l. ...elems + ...);
}
static_assert(local(1, 2, 3) == 6);

// The ellipsis is redundant, but allowed, if the object is not dependent.
constexpr Tuple<int, long> u{1, 2};
template <typename>
constexpr auto nonDependent() {
  return (u. ...elems + ...);
}
static_assert(nonDependent<void>() == 3);

} // namespace ObjectAccess

namespace QualifiedAccess {

template <typename V>
constexpr auto sumSizes() {
  return (V::...sizes + ...);
}
static_assert(sumSizes<Tuple<char, short, int>>() == 7);

template <typename V, unsigned I>
constexpr auto getSize() {
  return V::...sizes...[I];
}
static_assert(getSize<Tuple<char, long>, 1>() == sizeof(long));

} // namespace QualifiedAccess

namespace Errors {

template <typename V>
int notAPack(V v) {
  return (v. ...x + ...); // expected-error {{'x' is not a member pack}}
}
int a = notAPack(Tuple<int>{}); // expected-note {{in instantiation of}}
// expected-note@#tuple-x {{declared here}}

template <typename V>
int noEllipsis(V v) {
  return v.elems; // expected-error {{member pack 'elems' must be named with '. ...'}}
}
int b = noEllipsis(Tuple<int>{}); // expected-note {{in instantiation of}}

template <typename V>
int noEllipsisArrow(V *v) {
  return v->elems; // expected-error {{member pack 'elems' must be named with '-> ...'}}
}
int c = noEllipsisArrow<Tuple<int>>(nullptr); // expected-note {{in instantiation of}}

template <typename V>
int noEllipsisStatic() {
  return V::sizes; // expected-error {{member pack 'sizes' must be named with '::...'}}
}
int d = noEllipsisStatic<Tuple<int>>(); // expected-note {{in instantiation of}}

template <typename V>
int staticNotAPack() {
  return (V::...y + ...); // expected-error {{'y' is not a member pack}}
}
int e = staticNotAPack<Tuple<int>>(); // expected-note {{in instantiation of}}

template <typename V, typename... U>
int mismatch(V v, U... u) {
  return ((v. ...elems + u) + ...); // expected-error {{pack expansion contains parameter packs 'elems' and 'u' that have different lengths (2 vs. 1)}}
}
int f = mismatch(Tuple<int, int>{}, 1); // expected-note {{in instantiation of}}

template <typename V>
int unexpanded(V v) {
  return v. ...elems; // expected-error {{expression contains unexpanded parameter pack 'elems'}}
}

template <typename V>
int staticUnexpanded() {
  return V::...sizes; // expected-error {{expression contains unexpanded parameter pack 'sizes'}}
}

template <typename V>
int notAClass() {
  return (V::...sizes + ...); // expected-error {{type 'int' cannot be used prior to '::' because it has no members}}
}
int g = notAClass<int>(); // expected-note {{in instantiation of}}

// A local class of a template is a dependent type: its member packs must be
// named with an ellipsis too.
template <typename... T>
constexpr auto localNoEllipsis(T... args) {
  struct L {
    T... elems;
  };
  L l{args...};
  return (l.elems + ...); // expected-error {{pack expansion does not contain any unexpanded parameter packs}}
}

} // namespace Errors
