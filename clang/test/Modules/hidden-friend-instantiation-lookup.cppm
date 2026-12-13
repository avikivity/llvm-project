// AST files leave hidden friends of implicit instantiations of class templates
// out of their namespace's lookup table. Check that argument-dependent lookup
// still finds them, that copies from different modules merge, and that
// redeclarations still find them.
//
// RUN: rm -rf %t
// RUN: split-file %s %t
//
// RUN: %clang_cc1 -std=c++20 -emit-reduced-module-interface %t/a.cppm -o %t/a.pcm
// RUN: %clang_cc1 -std=c++20 -emit-reduced-module-interface %t/b.cppm -o %t/b.pcm
// RUN: %clang_cc1 -std=c++20 -fprebuilt-module-path=%t -fsyntax-only -verify %t/adl.cpp
// RUN: %clang_cc1 -std=c++20 -fprebuilt-module-path=%t -fsyntax-only -verify %t/redecl.cpp
//
// RUN: %clang_cc1 -std=c++20 -emit-module-interface %t/a.cppm -o %t/a.pcm
// RUN: %clang_cc1 -std=c++20 -emit-module-interface %t/b.cppm -o %t/b.pcm
// RUN: %clang_cc1 -std=c++20 -fprebuilt-module-path=%t -fsyntax-only -verify %t/adl.cpp
// RUN: %clang_cc1 -std=c++20 -fprebuilt-module-path=%t -fsyntax-only -verify %t/redecl.cpp
//
// RUN: %clang_cc1 -std=c++20 -x c++-header -emit-pch %t/pch.h -o %t/pch.pch
// RUN: %clang_cc1 -std=c++20 -include-pch %t/pch.pch -fsyntax-only -verify %t/pch.cpp

//--- x.h
#pragma once
namespace n {
template <class T> struct X {
  friend constexpr int f(X) { return 1; }
  friend constexpr int f(X, int) { return 2; }
  friend constexpr int g(const X *) { return 3; }
  template <class U> friend constexpr int h(X, U) { return 4; }
};
template <class T> struct Y : X<T> {};
}

//--- a.cppm
module;
#include "x.h"
export module a;
export namespace n {
using n::X;
using n::Y;
constexpr int a() { return f(X<int>{}) + g((X<long> *)nullptr); }
}

//--- b.cppm
module;
#include "x.h"
export module b;
export namespace n {
using n::X;
constexpr int b() { return f(X<int>{}, 0); }
}

//--- adl.cpp
// expected-no-diagnostics
import a;
import b;
static_assert(f(n::X<int>{}) == 1);
static_assert(f(n::X<int>{}, 0) == 2);
static_assert(g((n::X<long> *)nullptr) == 3);
static_assert(f(n::Y<int>{}) == 1);
static_assert(h(n::X<int>{}, 0) == 4);
static_assert(n::a() + n::b() == 6);

//--- redecl.cpp
import a;
namespace n {
constexpr int f(X<int>);
long f(X<int>, int); // expected-error {{functions that differ only in their return type cannot be overloaded}}
                     // expected-note@x.h:5 {{previous declaration is here}}
constexpr int g(const X<long> *);
}
static_assert(n::f(n::X<int>{}) == 1);
static_assert(n::g(nullptr) == 3);
struct Z {
  friend constexpr int n::f(n::X<int>);
  friend constexpr int n::g(const n::X<int> *);
};

//--- pch.h
#include "x.h"
constexpr int h() { return f(n::X<int>{}) + f(n::X<char>{}, 0); }

//--- pch.cpp
// expected-no-diagnostics
static_assert(h() == 3);
static_assert(f(n::X<int>{}) == 1);
namespace n { constexpr int f(X<char>, int); }
static_assert(n::f(n::X<char>{}, 0) == 2);
