// RUN: %clang_cc1 -std=c++2c -triple x86_64-linux-gnu -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++2c -triple x86_64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefix=MANGLE

template <typename... T>
struct Tuple {
  T... elems;
  Tuple(T... args) : elems(args)... {}
  auto second() { return elems...[1]; }
};

template <typename... T>
struct Variant {
  union { T... alts; };
  int index;
  double asDouble() { return alts...[1]; }
};

// CHECK-DAG: %struct.Tuple = type { i8, i32, double }
// CHECK-DAG: %struct.Variant = type { %union.anon, i32 }
// CHECK-DAG: %union.anon = type { double }
// CHECK-DAG: @_ZN7StaticsIJiiEE6vals.0E = linkonce_odr global i32 4, comdat
// CHECK-DAG: @_ZN7StaticsIJiiEE6vals.1E = linkonce_odr global i32 4, comdat
// CHECK-DAG: @_ZN9OutOfLineIJciEE6muts.0E = linkonce_odr global i8 10, comdat
// CHECK-DAG: @_ZN9OutOfLineIJciEE6muts.1E = linkonce_odr global i32 40, comdat

Tuple<char, int, double> t('a', 2, 3.0);
Variant<int, double> v;

int second() { return t.second(); }
double asDouble() { return v.asDouble(); }

// CHECK-LABEL: define linkonce_odr noundef i32 @_ZN5TupleIJcidEE6secondEv(
// CHECK:         %[[SECOND:.*]] = getelementptr inbounds nuw %struct.Tuple, ptr %{{.*}}, i32 0, i32 1
// CHECK:         load i32, ptr %[[SECOND]]

// CHECK-LABEL: define linkonce_odr noundef double @_ZN7VariantIJidEE8asDoubleEv(
// CHECK:         %[[UNION:.*]] = getelementptr inbounds nuw %struct.Variant, ptr %{{.*}}, i32 0, i32 0
// CHECK:         load double, ptr %[[UNION]]

// The constructor initializes each element of the pack.
// CHECK-LABEL: define linkonce_odr void @_ZN5TupleIJcidEEC2Ecid(
// CHECK:         %[[E0:.*]] = getelementptr inbounds nuw %struct.Tuple, ptr %{{.*}}, i32 0, i32 0
// CHECK:         store i8 %{{.*}}, ptr %[[E0]]
// CHECK:         %[[E1:.*]] = getelementptr inbounds nuw %struct.Tuple, ptr %{{.*}}, i32 0, i32 1
// CHECK:         store i32 %{{.*}}, ptr %[[E1]]
// CHECK:         %[[E2:.*]] = getelementptr inbounds nuw %struct.Tuple, ptr %{{.*}}, i32 0, i32 2
// CHECK:         store double %{{.*}}, ptr %[[E2]]

// The elements of a static data member pack are distinct variables; their
// names are mangled with their position.
template <typename... T>
struct Statics {
  static inline T... vals = T(sizeof(T));
};

const int *firstStatic() { return &Statics<int, int>::vals...[0]; }
const int *secondStatic() { return &Statics<int, int>::vals...[1]; }

template <typename... T>
struct OutOfLine {
  static T... muts;
};
template <typename... T> T... OutOfLine<T...>::muts = T(10 * sizeof(T));

char *firstOutOfLine() { return &OutOfLine<char, int>::muts...[0]; }
int *secondOutOfLine() { return &OutOfLine<char, int>::muts...[1]; }

// The mangling of sizeof... of a member pack of a dependent class is not
// specified: it is mangled like the expression naming the pack.
template <typename V>
auto countedArray(V) -> char (*)[sizeof...(V::...elems)] { return nullptr; }
template <typename V>
auto countedArrayObject(V v) -> char (*)[sizeof...(v. ...elems)] {
  return nullptr;
}
void useCountedArrays() {
  countedArray(t);
  countedArrayObject(t);
}

// MANGLE-DAG: define {{.*}} @_Z12countedArrayI5TupleIJcidEEEPAsZsrT_5elems_cS2_(
// MANGLE-DAG: define {{.*}} @_Z18countedArrayObjectI5TupleIJcidEEEPAsZdtfp_5elems_cT_(

// sizeof... of a member pack or an alias pack of the class, once it is
// instantiated, is mangled as the name of the pack.
template <typename... T>
struct Sized {
  T... elems;
  using ...types = T;
  template <typename U>
  static auto byMember(U) -> char (*)[sizeof...(elems) + sizeof(U)] {
    return nullptr;
  }
  template <typename U>
  static auto byAlias(U) -> char (*)[sizeof...(types) + sizeof(U)] {
    return nullptr;
  }
};
void useSized() {
  Sized<int, char>::byMember(1L);
  Sized<int, char>::byAlias(1L);
}

// MANGLE-DAG: define {{.*}} @_ZN5SizedIJicEE8byMemberIlEEPAplsZ5elemsstT__cS2_(
// MANGLE-DAG: define {{.*}} @_ZN5SizedIJicEE7byAliasIlEEPAplsZ5typesstT__cS2_(
