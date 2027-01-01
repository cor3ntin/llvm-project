// RUN: %clang_cc1 -std=c++2c -ast-dump -ast-dump-filter Test %s | FileCheck %s
// RUN: %clang_cc1 -std=c++2c -ast-print %s | FileCheck %s --check-prefix=PRINT

template <typename... T>
struct Test {
  T... elems;
  union { T... alts; };
};
template struct Test<int, char>;

// CHECK-LABEL: ClassTemplateDecl {{.*}} Test
// CHECK:         FieldDecl {{.*}} elems 'T...'
// CHECK:         FieldDecl {{.*}} alts 'T...'
// CHECK:         IndirectFieldDecl {{.*}} implicit alts 'T...'

// CHECK-LABEL: ClassTemplateSpecializationDecl {{.*}} struct Test definition
// CHECK:         FieldDecl [[ELEM0:0x[0-9a-f]+]] {{.*}} elems 'int'
// CHECK-NEXT:    FieldDecl [[ELEM1:0x[0-9a-f]+]] {{.*}} elems 'char'
// CHECK-NEXT:    MemberPackDecl {{.*}} elems 'T...'
// CHECK-NEXT:      Field [[ELEM0]] 'elems' 'int'
// CHECK-NEXT:      Field [[ELEM1]] 'elems' 'char'
// CHECK:         CXXRecordDecl {{.*}} union definition
// CHECK:           FieldDecl [[ALT0:0x[0-9a-f]+]] {{.*}} alts 'int'
// CHECK-NEXT:      FieldDecl [[ALT1:0x[0-9a-f]+]] {{.*}} alts 'char'
// CHECK-NEXT:      MemberPackDecl {{.*}} alts 'T...'
// CHECK-NEXT:        Field [[ALT0]] 'alts' 'int'
// CHECK-NEXT:        Field [[ALT1]] 'alts' 'char'
// CHECK:         IndirectFieldDecl [[IND0:0x[0-9a-f]+]] {{.*}} implicit alts 'int'
// CHECK:         IndirectFieldDecl [[IND1:0x[0-9a-f]+]] {{.*}} implicit alts 'char'
// CHECK:         MemberPackDecl {{.*}} implicit alts 'T...'
// CHECK-NEXT:      IndirectField [[IND0]] 'alts' 'int'
// CHECK-NEXT:      IndirectField [[IND1]] 'alts' 'char'

template <typename... T>
struct TestStatic {
  static constexpr T... vals = T();
};
template struct TestStatic<int, char>;

template <typename V>
auto TestDependent(V v) { return (v. ...elems + ...); }

// CHECK-LABEL: ClassTemplateDecl {{.*}} TestStatic
// CHECK: VarDecl [[PATTERN:0x[0-9a-f]+]] {{.*}} vals 'const T...' static inline constexpr cinit pack
// CHECK: VarDecl [[V0:0x[0-9a-f]+]] {{.*}} vals 'const int' {{.*}}instantiated_from [[PATTERN]]
// CHECK: VarDecl [[V1:0x[0-9a-f]+]] {{.*}} vals 'const char' {{.*}}instantiated_from [[PATTERN]]
// CHECK: MemberPackDecl {{.*}} vals 'const T...'
// CHECK-NEXT: Var [[V0]] 'vals' 'const int'
// CHECK-NEXT: Var [[V1]] 'vals' 'const char'

// CHECK-LABEL: FunctionTemplateDecl {{.*}} TestDependent
// CHECK: CXXFoldExpr
// CHECK: CXXDependentScopeMemberExpr {{.*}} '<dependent type>' lvalue . ...elems

template <typename V>
unsigned TestSizeof(const V &v) {
  return sizeof...(V::...elems) + sizeof...(v. ...elems);
}

// CHECK-LABEL: FunctionTemplateDecl {{.*}} TestSizeof
// CHECK: SizeOfPackExpr {{.*}} '{{.*}}'{{$}}
// CHECK-NEXT: DependentScopeDeclRefExpr {{.*}} '<dependent type>' lvalue ...elems
// CHECK: SizeOfPackExpr {{.*}} '{{.*}}'{{$}}
// CHECK-NEXT: CXXDependentScopeMemberExpr {{.*}} '<dependent type>' lvalue . ...elems

// PRINT: return sizeof...(V::...elems) + sizeof...(v. ...elems);
