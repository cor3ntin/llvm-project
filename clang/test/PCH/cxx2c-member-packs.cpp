// RUN: %clang_cc1 -std=c++2c -emit-pch -o %t %s
// RUN: %clang_cc1 -std=c++2c -include-pch %t -fsyntax-only -verify %s

// expected-no-diagnostics

#ifndef HEADER
#define HEADER

template <typename... T>
struct Tuple {
  T... elems;
  constexpr Tuple(T... args) : elems(args)... {}
  constexpr auto sum() const { return (elems + ...); }
  template <unsigned I> constexpr auto get() const { return elems...[I]; }
};

// Instantiated in the PCH.
constexpr Tuple<int, long> InPCH(1, 2);

#else

static_assert(InPCH.sum() == 3);
static_assert(InPCH.get<1>() == 2);
static_assert(Tuple<int, int, int>(1, 2, 3).sum() == 6);

#endif
