///                                                                           
/// Langulus::CT                                                              
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: MIT                                              
///                                                                           
#pragma once
#include "Types.hpp"

LglsDisableWarningPush
LglsDisableWarning_NonTemplateFriend

namespace Langulus
{
   template<class ID, class...T>
   struct StaticTypeSet : Types<T...> {};

   namespace Inner
   {
      template<class ID, int>
      struct StaticTypeSetAt {
         auto friend StaticTypeSetGet(StaticTypeSetAt);
      };
      
      template<class ID, int N, class T>
      struct StaticTypeSetSet {
         auto friend StaticTypeSetGet(StaticTypeSetAt<ID, N>) {
            return T{};
         }
      };

      template<class ID, class T, template<class, class...> class TList, class...Ts>
      consteval auto StaticTypeSetInsert(TList<ID, Ts...>) {
         if constexpr ((::std::is_same_v<Ts, T> or ...))
            return TList<ID, Ts...> {};
         else
            return TList<ID, Ts..., T> {};
      }

      struct TestStaticTypeSet;
      struct TestStaticTypeSet2;
   }

   template<class ID, class T, int N = 0, auto unique = []{}>
   consteval bool StaticTypeSetInsert() {
      if constexpr (requires { StaticTypeSetGet(Inner::StaticTypeSetAt<ID, N>{}); }) {
         if constexpr (::std::is_same_v<typename decltype(StaticTypeSetGet(Inner::StaticTypeSetAt<ID, N>{}))::template At<N>, T>)
            return false;
         else 
            return StaticTypeSetInsert<ID, T, N+1, unique>();
      }
      else if constexpr (N == 0) {
         (void) Inner::StaticTypeSetSet<ID, N, StaticTypeSet<ID, T>>{};
         return true;
      }
      else {
         (void) Inner::StaticTypeSetSet<ID, N, decltype(
            Inner::StaticTypeSetInsert<ID, T>(StaticTypeSetGet(
               Inner::StaticTypeSetAt<ID, N-1>{}
            ))
         )>{};
         return true;
      }
   }

   template<class ID, auto unique = []{}, int N = 0>
   consteval auto GetStaticTypeSet() {
      if constexpr (requires { StaticTypeSetGet(Inner::StaticTypeSetAt<ID, N>{}); })
         return GetStaticTypeSet<ID, unique, N+1>();
      else if constexpr (N == 0)
         return StaticTypeSet<ID>{};
      else
         return StaticTypeSetGet(Inner::StaticTypeSetAt<ID, N-1>{});
   }

   template<class ID, auto unique = []{}, int N = 0>
   consteval int GetStaticTypeSetSize() {
      if constexpr (requires { StaticTypeSetGet(Inner::StaticTypeSetAt<ID, N>{}); })
         return GetStaticTypeSetSize<ID, unique, N+1>();
      else
         return N;
   }

   template<class ID, class T, int N = 0, auto unique = []{}>
   consteval int GetStaticTypeSetIndex() {
      if constexpr (requires { StaticTypeSetGet(Inner::StaticTypeSetAt<ID, N>{}); }) {
         if constexpr (::std::is_same_v<typename decltype(StaticTypeSetGet(Inner::StaticTypeSetAt<ID, N>{}))::template At<N>, T>)
            return N;
         else 
            return GetStaticTypeSetIndex<ID, T, N+1, unique>();
      }
      else if constexpr (N == 0) {
         (void) Inner::StaticTypeSetSet<ID, N, StaticTypeSet<ID, T>>{};
         return 0;
      }
      else {
         (void) Inner::StaticTypeSetSet<ID, N, decltype(
            Inner::StaticTypeSetInsert<ID, T>(StaticTypeSetGet(
               Inner::StaticTypeSetAt<ID, N-1>{}
            ))
         )>{};
         return N;
      }
   }

   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet>()), StaticTypeSet<Inner::TestStaticTypeSet>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet>() == 0);
   static_assert(StaticTypeSetInsert<Inner::TestStaticTypeSet, int>());
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet>()), StaticTypeSet<Inner::TestStaticTypeSet, int>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet>() == 1);
   static_assert(StaticTypeSetInsert<Inner::TestStaticTypeSet, float>());
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet>()), StaticTypeSet<Inner::TestStaticTypeSet, int, float>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet>() == 2);
   static_assert(not StaticTypeSetInsert<Inner::TestStaticTypeSet, int>());
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet>()), StaticTypeSet<Inner::TestStaticTypeSet, int, float>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet>() == 2);
   static_assert(not StaticTypeSetInsert<Inner::TestStaticTypeSet, float>());
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet>()), StaticTypeSet<Inner::TestStaticTypeSet, int, float>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet>() == 2);
   static_assert(StaticTypeSetInsert<Inner::TestStaticTypeSet, bool>());
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet>()), StaticTypeSet<Inner::TestStaticTypeSet, int, float, bool>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet>() == 3);

   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet2>()), StaticTypeSet<Inner::TestStaticTypeSet2>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet2>() == 0);
   static_assert(GetStaticTypeSetIndex<Inner::TestStaticTypeSet2, int>() == 0);
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet2>()), StaticTypeSet<Inner::TestStaticTypeSet2, int>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet2>() == 1);
   static_assert(GetStaticTypeSetIndex<Inner::TestStaticTypeSet2, float>() == 1);
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet2>()), StaticTypeSet<Inner::TestStaticTypeSet2, int, float>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet2>() == 2);
   static_assert(GetStaticTypeSetIndex<Inner::TestStaticTypeSet2, int>() == 0);
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet2>()), StaticTypeSet<Inner::TestStaticTypeSet2, int, float>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet2>() == 2);
   static_assert(GetStaticTypeSetIndex<Inner::TestStaticTypeSet2, float>() == 1);
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet2>()), StaticTypeSet<Inner::TestStaticTypeSet2, int, float>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet2>() == 2);
   static_assert(GetStaticTypeSetIndex<Inner::TestStaticTypeSet2, bool>() == 2);
   static_assert(::std::same_as<decltype(GetStaticTypeSet<Inner::TestStaticTypeSet2>()), StaticTypeSet<Inner::TestStaticTypeSet2, int, float, bool>>);
   static_assert(GetStaticTypeSetSize<Inner::TestStaticTypeSet>() == 3);
}

LglsDisableWarningPop
