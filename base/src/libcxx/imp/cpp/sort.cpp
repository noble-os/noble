// Adapted from LLVM's libcxx/src/algorithm.cpp.
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Modifications for NobleOS
// Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

#include <auxid/macros.hpp>

AU_PROFILE(trusted, "only instantiates the sort of libc++, with the names and types that its headers declare");

#include <algorithm>
#include <bit>

namespace std::inline _LIBCPP_ABI_NAMESPACE
{

  template<class Comp, class RandomAccessIterator>
  auto __sort(RandomAccessIterator first, RandomAccessIterator last, Comp) -> void
  {
    if (first == last)
      return;

    auto depth_limit = 2 * std::__bit_log2(static_cast<size_t>(last - first));

    std::__introsort<_ClassicAlgPolicy, ranges::less, RandomAccessIterator,
                     __use_branchless_sort<ranges::less, RandomAccessIterator>>(first, last, ranges::less{},
                                                                                depth_limit);
  }

  // clang-format off
template void __sort<__less<char>&, char*>(char*, char*, __less<char>&);
template void __sort<__less<signed char>&, signed char*>(signed char*, signed char*, __less<signed char>&);
template void __sort<__less<unsigned char>&, unsigned char*>(unsigned char*, unsigned char*, __less<unsigned char>&);
template void __sort<__less<short>&, short*>(short*, short*, __less<short>&);
template void __sort<__less<unsigned short>&, unsigned short*>(unsigned short*, unsigned short*, __less<unsigned short>&);
template void __sort<__less<int>&, int*>(int*, int*, __less<int>&);
template void __sort<__less<unsigned>&, unsigned*>(unsigned*, unsigned*, __less<unsigned>&);
template void __sort<__less<long>&, long*>(long*, long*, __less<long>&);
template void __sort<__less<unsigned long>&, unsigned long*>(unsigned long*, unsigned long*, __less<unsigned long>&);
template void __sort<__less<long long>&, long long*>(long long*, long long*, __less<long long>&);
template void __sort<__less<unsigned long long>&, unsigned long long*>(unsigned long long*, unsigned long long*, __less<unsigned long long>&);
template void __sort<__less<float>&, float*>(float*, float*, __less<float>&);
template void __sort<__less<double>&, double*>(double*, double*, __less<double>&);
template void __sort<__less<long double>&, long double*>(long double*, long double*, __less<long double>&);
  // clang-format on

} // namespace std::inline _LIBCPP_ABI_NAMESPACE
