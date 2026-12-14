///                                                                           
/// Langulus::CT                                                              
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: MIT                                              
///                                                                           
#pragma once
#include "Akin.hpp"
#include "../Typenav.hpp"
#include "../Utils/Types.hpp"

#if LANGULUS(DEBUG)
   /// Using NameOf all over the place can be costly to build time            
   #include "../NameOf.hpp"
#endif


namespace Langulus::CTTI
{
   /// Defines morphism(s). Each time you specialize Morphism<X>, you can     
   /// define converters from multiple places in undefined order. These will  
   /// be collected the first time you reflect a type (once per boundary).    
   /// Make sure you include all relevant converters before type is used.     
   template<class FROM, int UNIQUE>
   struct Morphism;

   namespace Inner
   {
      template<class>
      struct MorphismSet;
   }
}

namespace Langulus::CT
{
   /// Check if 'FROM' is implicitly convertible to all 'TO'                  
   template<class FROM, class...TO>
   concept ConvertibleImplicit = PartialValidate<TO...> and (
         std::is_convertible_v<DecvqAll<ShedDeref<FROM>>, DecvqAll<ShedDeref<TO>>>
      and ...);

   /// Check if 'FROM' is explicitly convertible to all 'TO'                  
   ///   @attention this is also true if TO is aggregate containing FROM      
   template<class FROM, class...TO>
   concept ConvertibleExplicit = PartialValidate<TO...> and (
         std::constructible_from<DecvqAll<ShedDeref<TO>>, DecvqAll<ShedDeref<FROM>>>
      and ...);

   namespace Inner
   {
      /// Gather all defined CTTI::Morphism(s) from type T                    
      ///   @return a type list containing all declared conversions           
      template<class T, int PROGRESS = 0, class...PREV>
      constexpr auto GetMorphismsFrom(Types<PREV...>&& prev) {
         static_assert(NotConvoluted<T>, "Strip qualifiers first");
         static_assert(NotReference<T>,  "Strip references first");
         static_assert(NotSheddable<T>,  "Strip sheddables first");
         static_assert(::std::is_same_v<DecvqAll<T>, T>,
            "Strip all decorations on all indirections first");
         static_assert((::std::is_same_v<DecvqAll<PREV>, PREV> and ...),
            "Strip all decorations on all indirections first");
         
         using M = CTTI::Morphism<T, PROGRESS>;
         if constexpr (requires { M{}; }) {
            constexpr typename M::To to;
            ForEach(to, []<class TO> {
               static_assert(NotConvoluted<TO>, "Strip qualifiers first");
               static_assert(NotReference<TO>,  "Strip references first");
               static_assert(NotSheddable<TO>,  "Strip sheddables first");
               #if LANGULUS(DEBUG)
                  if constexpr (Types<PREV...>::template Contains<TO>) {
                     constexpr auto debug_redef = []<int...P_DEBUG>(::std::integer_sequence<int, P_DEBUG...>) {
                        auto find_offender = []<class M_DEBUG>(M_DEBUG) {
                           if constexpr (M_DEBUG::To::template Contains<TO>)
                              return ": " + CppNameOf<M_DEBUG>() + " at " + M_DEBUG::Where;
                           else
                              return Langulus::Literal {""};
                        };
                        return ((find_offender(CTTI::Morphism<T, PROGRESS - P_DEBUG - 1>{})) + ... + Langulus::Literal {""});
                     };

                     static_assert(not Types<PREV...>::template Contains<TO>,
                        "Morphism redefinition: conversion to " + NameOf<TO>() +
                        " in morphism declaration " + CppNameOf<M>() + " at " + M::Where +
                        " was already mentioned in one of the previous declarations"
                        + debug_redef(::std::make_integer_sequence<int, PROGRESS>{})
                     );
                  }
               #else
                  static_assert(not Types<PREV...>::template Contains<TO>,
                     "Morphism redefinition"
                  );
               #endif
            });
            return GetMorphismsFrom<T, PROGRESS + 1>(prev + to);
         }
         else return prev;
      }

      /// Find the CTTI::Morphism declaration that utilizes FROM -> TO        
      ///   @attention each call to this function is a uniquely defined one,  
      ///      and the result might change depending on the include-chain at  
      ///      the point of instantiation.                                    
      template<class FROM, class TO, int PROGRESS = 0, auto UNIQUE = []{}>
      consteval int FindMorphism() {
         static_assert(NotConvoluted<FROM, TO>, "Strip qualifiers first");
         static_assert(NotReference<FROM, TO>,  "Strip references first");
         static_assert(NotSheddable<FROM, TO>,  "Strip sheddables first");
         static_assert(::std::is_same_v<DecvqAll<FROM>, FROM>,
            "Strip all decorations on all indirections first in FROM");
         static_assert(::std::is_same_v<DecvqAll<TO>, TO>,
            "Strip all decorations on all indirections first in TO");

         using M = CTTI::Morphism<FROM, PROGRESS>;
         if constexpr (requires { M{}; }) {
            constexpr typename M::To to;
            if constexpr (to.template Contains<TO>) {
               // Prioritize concrete specializations over concept ones 
               if constexpr (requires { typename M::Conceptual; }) {//TODO i initially forgot to add this to the implementation, but tests still passed - make sure we add more tests and evaluate if this is necessary at all
                  constexpr int concrete = FindMorphism<FROM, TO, PROGRESS + 1, UNIQUE>();
                  if constexpr (concrete == -1)
                     return PROGRESS;
                  else
                     return concrete;
               }
               else return PROGRESS;
            }
            else return FindMorphism<FROM, TO, PROGRESS + 1, UNIQUE>();
         }
         else return -1;
      }
   }

   /// Check if 'FROM' is convertible to all 'TO', as per the Langulus        
   /// specification. Only such morphisms are reflected!                      
   ///   @attention this concept might change at compile-time! This should be 
   ///      detected by the compiler, so don't worry! If it happens, you can  
   ///      fix it by including the same headers everywhere it is used.       
   template<class FROM, class...TO>
   concept ConvertibleCustom = PartialValidate<TO...> and (
         (Inner::FindMorphism<DecvqAll<ShedDeref<FROM>>,
                              DecvqAll<ShedDeref<TO>>, 0>() >= 0
         ) and ...);

   /// Check if 'FROM' is convertible to all 'TO', as per C++ specification   
   ///   @attention this is also true if TO are aggregates _containing_ FROM  
   ///   @attention this concept might change at compile-time! This should be 
   ///      detected by the compiler, so don't worry! If it happens, you can  
   ///      fix it by including the same headers everywhere it is used.       
   template<class FROM, class...TO>
   concept Convertible = PartialValidate<TO...>
       and ((ConvertibleImplicit<FROM, TO>
          or ConvertibleExplicit<FROM, TO>
          or ConvertibleCustom  <FROM, TO>
       ) and ...);

   /// Check if 'FROM' is somehow convertible to one of 'TO', as per C++      
   /// specification                                                          
   ///   @attention this is also true if one of TO is aggregate of FROM       
   ///   @attention this concept might change at compile-time! This should be 
   ///      detected by the compiler, so don't worry! If it happens, you can  
   ///      fix it by including the same headers everywhere it is used.       
   template<class FROM, class...TO>
   concept ConvertibleToOneOf = PartialValidate<TO...>
       and ((ConvertibleImplicit<FROM, TO>
          or ConvertibleExplicit<FROM, TO>
          or ConvertibleCustom  <FROM, TO>
       ) or ...);
}

namespace Langulus
{ 
   /// Get the reflected morphisms from T to other types                      
   ///   @attention order is not deterministic! GCC scans declarations in     
   ///      reverse, for example. Different include chains can produce        
   ///      completely different results. Either way, ordering doesn't really 
   ///      matter, as long as the morphisms are out there.                   
   template<class T>
   using GatherMorphismsFrom = decltype(
      CT::Inner::GetMorphismsFrom<DecvqAll<Deref<T>>>(Types<>{})
   );
      
   /// Convert from one type to another, utilizing CTTI definitions.          
   ///   @attention there is a major difference between conversion and        
   ///      serialization. For example, you can't convert Text -> Text, as    
   ///      the same type is never converter to itself. However, you can      
   ///      serialize Text ~> Text, which will wrap the contents in quotes,   
   ///      and produce a completely different string. They both count as     
   ///      morphisms, but have completely different outcomes.                
   ///   @attention serialization uses conversion routines internally as      
   ///      fallback, but these can be overriden with serialization rules.    
   ///      In other words: serialization is an indirection on top of         
   ///      conversion.                                                       
   template<class TO, class FROM>
   constexpr auto Convert(FROM const& from) -> TO {
      static_assert(CT::NotReference<TO, FROM>, "Strip references first");
      static_assert(CT::NotSheddable<TO, FROM>, "Strip sheddables first");

      if constexpr (Same<TO, FROM>)
         return from;
      else {
         using DFROM = DecvqAll<FROM>;
         using DTO   = DecvqAll<TO>;

         #if LANGULUS(DEBUG)
            constexpr auto FROMname = NameOf<FROM>();
            constexpr auto TOname   = NameOf<TO>();
         #endif   

         constexpr int found = CT::Inner::FindMorphism<DFROM, DTO, 0>();
         #if LANGULUS(DEBUG)
            static_assert(found != -1,
               FROMname + " can't be converted to " + TOname + " - "
               "use LANGULUS_MORPHISM, LANGULUS_MORPHISM_CUSTOM, "
               "LANGULUS_MORPHISM_CONCEPT, or LANGULUS_MORPHISM_CONCEPT_CUSTOM "
               "to define the morphism. Langulus requires this even if "
               "cast operators and constructors already exist, to avoid "
               "asymmetries between scripted and coded behavior."
            );
         #else
            static_assert(found != -1,
               "FROM can't be converted to TO - "
               "use LANGULUS_MORPHISM, LANGULUS_MORPHISM_CUSTOM, "
               "LANGULUS_MORPHISM_CONCEPT, or LANGULUS_MORPHISM_CONCEPT_CUSTOM "
               "to define the morphism. Langulus requires this even if "
               "cast operators and constructors already exist, to avoid "
               "asymmetries between scripted and coded behavior."
            );
         #endif

         using M = CTTI::Morphism<DFROM, found>;
         if constexpr (requires { {M::template Convert<DTO>(from)} -> ::std::same_as<DTO>; })
            return M::template Convert<DTO>(from);
         else if constexpr (CT::ConvertibleImplicit<DFROM, DTO>)
            return DTO(from);
         else if constexpr (CT::ConvertibleExplicit<DFROM, DTO>)
            return /*DTO{*/static_cast<DTO>(const_cast<DFROM&>(from));//};
         else {
            #if LANGULUS(DEBUG)
               static_assert(false,
                  "Despite the appropriate morphism being declared at " + M::Where + ", "
                  + FROMname + " can't be converted to " + TOname + ", "
                  "because it lacks the functionality to do so. Either use "
                  "LANGULUS_MORPHISM_CUSTOM(" + FROMname + ", " + TOname + ", {<custom conversion logic>}), "
                  "or LANGULUS_MORPHISM_CONCEPT_CUSTOM(<some concept that includes " + FROMname + 
                  ">, {<custom conversion logic>}, " + TOname + "), "
                  "or, if possible, define an implicit constructor in " + TOname + ", "
                  "or an implicit/explicit cast operator in " + FROMname
               );
            #else
               static_assert(false,
                  "Despite the appropriate morphism being declared, "
                  "FROM can't be converted to TO, "
                  "because it lacks the functionality to do so. Either use "
                  "LANGULUS_MORPHISM_CUSTOM(FROM, TO, {<custom conversion logic>}), "
                  "or LANGULUS_MORPHISM_CONCEPT_CUSTOM(<some concept that includes FROM"
                  ">, {<custom conversion logic>}, TO), "
                  "or, if possible, define an implicit constructor in TO, "
                  "or an implicit/explicit cast operator in FROM"
               );
            #endif
            return {};
         }
      }
   }
}

#include "../Utils/StaticSet.hpp"

/// Defines a concept-based morphism from a type to as many other types.      
/// The morphism will rely on available constructors and cast operators.      
///   @attention use this macro in the global namespace                       
///   @attention concept-based morphisms have lower priority than type-based  
#define LANGULUS_MORPHISM_CONCEPT(FROM, ...) \
   namespace Langulus::CTTI { \
      template<FROM T, int UNIQUE> requires (UNIQUE == GetStaticSetIndex<Inner::MorphismSet<T>, HERE()>()) \
      struct Morphism<T, UNIQUE> { \
         DEBUGGERY(static constexpr Literal Where = HERE()); \
         static constexpr bool Conceptual = true; \
         using To = Types<__VA_ARGS__>; \
         static_assert(not To::Empty, "Empty morphisms not allowed"); \
         static_assert(::std::is_same_v<DecvqAll<T>, T>, "Strip all decorations on all indirections first"); \
      }; \
   }

/// Defines a concept-based morphism from a type to as many other types.      
/// You have to provide a custom conversion routine.                          
///   @attention use this macro in the global namespace                       
///   @attention concept-based morphisms have lower priority than type-based  
#define LANGULUS_MORPHISM_CONCEPT_CUSTOM(FROM, BODY, ...) \
   namespace Langulus::CTTI { \
      template<FROM T, int UNIQUE> requires (UNIQUE == GetStaticSetIndex<Inner::MorphismSet<T>, HERE()>()) \
      struct Morphism<T, UNIQUE> { \
         DEBUGGERY(static constexpr Literal Where = HERE()); \
         static constexpr bool Conceptual = true; \
         using To = Types<__VA_ARGS__>; \
         static_assert(not To::Empty, "Empty morphisms not allowed"); \
         static_assert(::std::is_same_v<DecvqAll<T>, T>, "Strip all decorations on all indirections first"); \
         template<class TO> \
         static constexpr TO Convert(ConstAll<T&> from) BODY \
      }; \
   }

/// Defines a type-based morphism from a type to as many other types.         
/// The morphism will rely on available constructors and cast operators.      
///   @attention use this macro in the global namespace                       
#define LANGULUS_MORPHISM(FROM, ...) \
   namespace Langulus::CTTI { \
      template<int UNIQUE> requires (UNIQUE == GetStaticSetIndex<Inner::MorphismSet<FROM>, HERE()>()) \
      struct Morphism<FROM, UNIQUE> { \
         DEBUGGERY(static constexpr Literal Where = HERE()); \
         using To = Types<__VA_ARGS__>; \
         static_assert(not To::Empty, "Empty morphisms not allowed"); \
         static_assert(::std::is_same_v<DecvqAll<FROM>, FROM>, "Strip all decorations on all indirections first"); \
      }; \
   }

/// Defines a type-based morphism from a type to as many other types.         
/// You have to provide a custom conversion routine.                          
///   @attention use this macro in the global namespace                       
#define LANGULUS_MORPHISM_CUSTOM(FROM, BODY, ...) \
   namespace Langulus::CTTI { \
      template<int UNIQUE> requires (UNIQUE == GetStaticSetIndex<Inner::MorphismSet<FROM>, HERE()>()) \
      struct Morphism<FROM, UNIQUE> { \
         DEBUGGERY(static constexpr Literal Where = HERE()); \
         using To = Types<__VA_ARGS__>; \
         static_assert(not To::Empty, "Empty morphisms not allowed"); \
         static_assert(::std::is_same_v<DecvqAll<FROM>, FROM>, "Strip all decorations on all indirections first"); \
         template<class TO> \
         static constexpr TO Convert(ConstAll<FROM&> from) BODY \
      }; \
   }
