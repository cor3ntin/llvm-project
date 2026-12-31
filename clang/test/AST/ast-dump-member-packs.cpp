// RUN: %clang_cc1 -std=c++2c -ast-dump -ast-dump-filter Test %s | FileCheck %s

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
// CHECK-NEXT:    FieldPackDecl {{.*}} elems 'T...'
// CHECK-NEXT:      Field [[ELEM0]] 'elems' 'int'
// CHECK-NEXT:      Field [[ELEM1]] 'elems' 'char'
// CHECK:         CXXRecordDecl {{.*}} union definition
// CHECK:           FieldDecl [[ALT0:0x[0-9a-f]+]] {{.*}} alts 'int'
// CHECK-NEXT:      FieldDecl [[ALT1:0x[0-9a-f]+]] {{.*}} alts 'char'
// CHECK-NEXT:      FieldPackDecl {{.*}} alts 'T...'
// CHECK-NEXT:        Field [[ALT0]] 'alts' 'int'
// CHECK-NEXT:        Field [[ALT1]] 'alts' 'char'
// CHECK:         IndirectFieldDecl [[IND0:0x[0-9a-f]+]] {{.*}} implicit alts 'int'
// CHECK:         IndirectFieldDecl [[IND1:0x[0-9a-f]+]] {{.*}} implicit alts 'char'
// CHECK:         FieldPackDecl {{.*}} implicit alts 'T...'
// CHECK-NEXT:      IndirectField [[IND0]] 'alts' 'int'
// CHECK-NEXT:      IndirectField [[IND1]] 'alts' 'char'
