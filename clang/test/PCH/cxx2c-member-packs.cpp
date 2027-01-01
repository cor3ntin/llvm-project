// RUN: %clang_cc1 -std=c++2c -emit-pch -o %t %s
// RUN: %clang_cc1 -std=c++2c -include-pch %t -fsyntax-only -verify %s

// RUN: %clang_cc1 -std=c++2c -triple x86_64-linux-gnu -fpch-instantiate-templates -emit-pch -o %t.inst %s
// RUN: %clang_cc1 -std=c++2c -triple x86_64-linux-gnu -include-pch %t.inst -emit-llvm -o - %s | FileCheck %s

// expected-no-diagnostics

#ifndef HEADER
#define HEADER

template <typename... T>
struct Tuple {
  T... elems;
  static constexpr T... sizes = T(sizeof(T));
  constexpr Tuple(T... args) : elems(args)... {}
  constexpr auto sum() const { return (elems + ...); }
  template <unsigned I> constexpr auto get() const { return elems...[I]; }
  static constexpr auto sumSizes() { return (sizes + ...); }
};

template <typename V>
constexpr auto sumOf(const V &v) {
  return (v. ...elems + ...);
}

template <typename V>
constexpr auto sumSizesOf() {
  return (V::...sizes + ...);
}

template <typename V> constexpr unsigned countElems() {
  return sizeof...(V::...elems);
}
template <typename V> constexpr unsigned countSizes(const V &v) {
  return sizeof...(v. ...sizes);
}

template <typename... T>
struct OutOfLine {
  static T... muts;
};
template <typename... T> T... OutOfLine<T...>::muts = T(10 * sizeof(T));

// Instantiated in the PCH.
constexpr Tuple<int, long> InPCH(1, 2);
static_assert(InPCH.sizes...[1] == sizeof(long));
inline int useInPCH() {
  return OutOfLine<char, int>::muts...[0] + OutOfLine<char, int>::muts...[1];
}

#else

static_assert(InPCH.sum() == 3);
static_assert(InPCH.get<1>() == 2);
static_assert(InPCH.sizes...[0] == sizeof(int));
static_assert(Tuple<int, long>::sumSizes() == sizeof(int) + sizeof(long));
static_assert(Tuple<int, int, int>(1, 2, 3).sum() == 6);
static_assert(sumOf(InPCH) == 3);
static_assert(sumSizesOf<Tuple<char, short>>() == 3);
static_assert(countElems<Tuple<int, char, long>>() == 3);
static_assert(countSizes(InPCH) == 2);

// The definitions of the elements stay distinct once deserialized.
// CHECK-DAG: @_ZN9OutOfLineIJciEE6muts.0E = linkonce_odr global i8 10
// CHECK-DAG: @_ZN9OutOfLineIJciEE6muts.1E = linkonce_odr global i32 40
// CHECK-LABEL: define {{.*}} @_Z5firstv
// CHECK: ret ptr @_ZN9OutOfLineIJciEE6muts.0E
char *first() { return &OutOfLine<char, int>::muts...[0]; }
// CHECK-LABEL: define {{.*}} @_Z6secondv
// CHECK: ret ptr @_ZN9OutOfLineIJciEE6muts.1E
int *second() { return &OutOfLine<char, int>::muts...[1]; }
int use() { return useInPCH(); }

#endif
