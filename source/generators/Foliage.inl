///                                                                           
/// Langulus::Module::Art::Geometry                                           
/// Copyright (c) 2016 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "../Mesh.hpp"
#include <Langulus/Math/Tags.hpp>
#include <Langulus/Primitives/TTriangle.hpp>
#include <Langulus/Math/Mapping.hpp>


namespace Langulus::Things
{
   /// An abstract foliage                                                    
   struct Foliage {
      using CTTI_Abstract = Yup;
   };
}

namespace Langulus::CT
{
   /// Concept for distinguishing box primitives                              
   template<class...T>
   concept Foliage = (DerivedFrom<T, Things::Foliage> and ...);
}


///                                                                           
///    Foliage mesh generators                                                
///                                                                           
///   @tparam T the primitive to use for point type and dimensions            
///   @tparam TOPOLOGY are we generating triangles/lines/points?              
template<CT::Foliage T, CT::Topology TOPOLOGY = Triangle>
struct GenerateFoliage {
   using PointType = typename T::PointType;
   static constexpr size_t Dimensions = T::MemberCount;

   static bool Default(Recipe&);
   static auto Detail(Mesh const*, LOD const&) -> Recipe;

   static void Indices(Mesh*);
   static void Positions(Mesh*);
   static void Normals(Mesh*);
   static void TextureCoords(Mesh*);
   static void Materials(Mesh*);
   static void Instances(Mesh*);
};

#define GENERATE() template<CT::Foliage T, CT::Topology TOPOLOGY> \
   void GenerateFoliage<T, TOPOLOGY>::


/// Default foliage generation                                                
///   @param d the descriptor to use                                          
///   @return a newly generated descriptor, with missing tags being set to    
///      their defaults                                                       
template<CT::Foliage T, CT::Topology TOPOLOGY>
bool GenerateFoliage<T, TOPOLOGY>::Default(Recipe& d) {
   if constexpr (CT::Triangle<TOPOLOGY>) {
      // Foliage made out of triangles                                  
      d.Set<Tags::Place>(MetaOf<TTriangle<PointType>>());
   }
   else return false;

   d.Set<Tags::Topology>(MetaOf<TOPOLOGY>());
   d.SetTarget<Things::Mesh>();
   return true;
}

/// Generate foliage level of detail, giving a LOD state                      
///   @param model the foliage generator                                      
///   @param lod the LOD state to generate                                    
///   @return a newly generated descriptor, for the LOD model you can use it  
///      to generate the new geometry                                         
template<CT::Foliage T, CT::Topology TOPOLOGY>
auto GenerateFoliage<T, TOPOLOGY>::Detail(Mesh const* model, LOD const&) -> Recipe {
   return Recipe::For<Things::Mesh>(model->GetDescriptor());
}

/// Generate positions for foliage                                            
///   @param model - the model to fill                                        
GENERATE() Positions(Mesh*) {
   TODO();
}

/// Generate normals for foliage                                              
///   @param model - the geometry instance to save data in                    
GENERATE() Normals(Mesh*) {
   TODO();
}

/// Generate indices for foliage                                              
///   @param model - the geometry instance to save data in                    
GENERATE() Indices(Mesh*) {
   TODO();
}

/// Generate texture coordinates for foliage                                  
///   @param model - the geometry instance to save data in                    
GENERATE() TextureCoords(Mesh*) {
   TODO();
}

GENERATE() Materials(Mesh*) {
   TODO();
}

GENERATE() Instances(Mesh*) {
   TODO();
}

#undef GENERATE