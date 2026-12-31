// RUN: %clang_cc1 -std=c++2c -triple x86_64-linux-gnu -emit-llvm -o - %s | FileCheck %s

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
