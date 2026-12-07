///                                                                           
/// Langulus::Module::Art::Geometry                                           
/// Copyright (c) 2016 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "Box.inl"
#include <Langulus/Math/Tags.hpp>
#include <Langulus/CppAPI/Image.hpp>
#include <Langulus/Math/Scale.hpp>

template<CT::CustomVector T>
struct TLabel;

namespace Langulus::Things
{
   /// An abstract label                                                      
   struct Label {
      using CTTI_Abstract = Yup;
      using CTTI_Concrete = TLabel<Vec3>;
   };
}

namespace Langulus::CT
{
   /// Concept for distinguishing labels                                      
   template<class...T>
   concept Label = (DerivedFrom<T, Things::Label> and ...);
}


///                                                                           
/// Label geometry generator                                                  
///                                                                           
/// origin                                                                    
/// v                                                                         
/// O-------+                                                                 
/// |       |-------+-------+-------+-------+ -----> +X                       
/// |   R   |   I   |   G   |   H   |   T   |                                 
/// |       |       |       |       |       |   \n                            
/// +-------+-------+-------+-------+-------+                                 
///                                                                           
/// +-------+-------+       +-------+-------+                                 
/// |   O   |   N   | space |   I   |   T   |                                 
/// |       |       |       |       |       |                                 
/// +-------+-------+       +-------+-------+                                 
/// |                                                                         
/// v +Y                                                                      
///                                                                           
template<CT::CustomVector T>
struct TLabel {
   using CTTI_POD    = Maybe<CT::POD<T>>;
   using CTTI_Typed  = TypeOf<T>;
   using CTTI_Bases  = Things::Label;

   using PointType = T;
   static constexpr size_t MemberCount = T::MemberCount;
   static_assert(MemberCount > 1, "Can't have one-dimensional label");

   Text mText;
   Scale2 mWrapArea;
   bool mWordWrap {};
   Vec2 mAlignment {};
   Real mCharSpacing {};
   Real mLineSpacing {};
   Real mBlankSpacing {};
   Real mTabSpacing {};
   Ref<Things::Font> mFont;
};


///                                                                           
///    Label mesh generators                                                  
///                                                                           
///   @tparam T the primitive to use for point type and dimensions            
///   @tparam TOPOLOGY are we generating triangles/lines/points?              
template<CT::Label T, CT::Topology TOPOLOGY = Triangle>
struct GenerateLabel {
   using PointType = typename T::PointType;
   using ScalarType = TypeOf<PointType>;
   static constexpr size_t Dimensions = T::MemberCount;

   static_assert(Exact<TOPOLOGY, Triangle>,
      "Label can be only have triangle topology");
   static_assert(Dimensions >= 2,
      "Label should be at least 2D");

   ///  3     2                                                               
   ///   +---+         Each glyph is indexed in this way                      
   ///   |  /|                                                                
   ///   | / |                                                                
   ///   |/  |                                                                
   ///   +---+                                                                
   ///  1     0                                                               
   static constexpr size_t VertexCount    = 4;
   static constexpr size_t TriangleCount  = 2;
   static constexpr size_t IndexCount     = TriangleCount * 3;

   /// Glyph's unique vertices                                                
   static constexpr Vec2 GlyphVertices[VertexCount] = {
      {1, 1},           // Bottom-right corner                          
      {0, 1},           // Bottom-left corner                           
      {1, 0},           // Top-right corner                             
      {0, 0}            // Top-left corner                              
   };

   /// Indices for a single glyph made of triangles (counter-clockwise)       
   static constexpr uint32_t GlyphIndices[IndexCount] = {
      0,2,1,2,3,1,
   };

   static bool Default(Recipe&);
   static auto Detail(Mesh const*, LOD const&) -> Recipe;

   static void Indices(Mesh*);
   static void Positions(Mesh*);
   static void Normals(Mesh*);
   static void TextureCoords(Mesh*);
   static void Materials(Mesh*);
   static void Instances(Mesh*);
};

#define GENERATE() template<CT::Label T, CT::Topology TOPOLOGY> \
   void GenerateLabel<T, TOPOLOGY>::


/// Default label generation                                                  
///   @param desc the descriptor to use                                       
///   @return a newly generated descriptor, with missing tags being set to    
///      their defaults                                                       
template<CT::Label T, CT::Topology TOPOLOGY>
bool GenerateLabel<T, TOPOLOGY>::Default(Recipe& d) {
   if constexpr (CT::Triangle<TOPOLOGY>) {
      // A sphere made out of triangles                                 
      d.Set<Tags::Place>(MetaOf<TTriangle<PointType>>());
      d.Set<Tags::Sampler>(MetaOf<Sampler2>());

      if constexpr (Dimensions >= 3)
         d.Set<Tags::Aim>(MetaOf<Normal3>());
   }
   else if constexpr (CT::Line<TOPOLOGY>) {
      // A sphere made out of lines                                     
      d.Set<Tags::Place>(MetaOf<TLine<PointType>>());
   }
   else if constexpr (CT::Point<TOPOLOGY>) {
      // A sphere made out of points                                    
      d.Set<Tags::Place>(MetaOf<PointType>());
   }
   else return false;

   d.Set<Tags::Topology>(MetaOf<TOPOLOGY>());
   d.Set<Tags::MapMode>(MapMode::Cube);
   d.SetTarget<Things::Mesh>();
   return true;
}

/// Generate label level of detail, giving a LOD state                        
///   @param model the generator                                              
///   @param lod the LOD state to generate                                    
///   @return the same descriptor, labels don't have LOD                      
template<CT::Label T, CT::Topology TOPOLOGY>
auto GenerateLabel<T, TOPOLOGY>::Detail(Mesh const* model, LOD const&) -> Recipe {
   return Recipe::For<Things::Mesh>(model->GetDescriptor());
}

/// Generate positions for label                                              
///   @param model the model to fill                                          
GENERATE() Positions(Mesh* model) {
   T label;
   model->GetDescriptor().ExtractData(label);
   TMany<PointType> data;
   data.Reserve(VertexCount * label.mText.GetCount());

   Vec2 limits;
   Vec2 scanned;
   for (auto const& c : label.mText) {
      auto const& glyph = label.mFont->GetGlyph(c);
      const auto o = scanned - glyph.mKerning + Vec2 {0, 0.5};

      // A 2D rectangle for each visible glyph                          
      // Each rectangle is glyphSize / fontSize wide [0;1]              
      switch (c) {
      case ' ':
         scanned[0] += label.mBlankSpacing + 1;
         break;
      case '\t':
         scanned[0] += label.mTabSpacing + 3;
         break;
      case '\n':
         scanned[0] = 0;
         scanned[1] += label.mLineSpacing + 1;
         break;
      default:
         for (auto& v : GlyphVertices)
            data << v + o;
         scanned[0] += label.mCharSpacing + 1;
      }

      limits = scanned.Max(limits);
   }

   if (limits[0] > 0)
      limits[1] += 1;
}

/// Generate indices for label                                                
///   @param model the geometry instance to save data in                      
GENERATE() Indices(Mesh* model) {
   T label;
   model->GetDescriptor().ExtractData(label);
   TMany<uint32_t> data;
   data.Reserve(IndexCount * label.mText.GetCount());

   size_t relevantCharIndex = 0;
   for (auto& c : label.mText) {
      if (IsSpace(c))
         continue;

      for (auto& i : GlyphIndices)
         data << relevantCharIndex * VertexCount + i;
      ++relevantCharIndex;
   }

   model->template Commit<Tags::Index>(Abandon(data));
}

/// Generate normals for label                                                
///   @param model the geometry instance to save data in                      
GENERATE() Normals(Mesh* model) {
   T label;
   model->GetDescriptor().ExtractData(label);
   constexpr Normal3 n = Axes::Backward<ScalarType>;
   TMany<Normal3> data;
   data.Reserve(VertexCount * label.mText.GetCount());

   for (auto& c : label.mText) {
      if (IsSpace(c))
         continue;

      for (auto& v : GlyphVertices) {
         (void)v;
         data << n;
      }
   }

   model->template Commit<Tags::Aim>(Abandon(data));
}

/// Generate texture coordinates for label                                    
///   @param model the geometry instance to save data in                      
GENERATE() TextureCoords(Mesh* model) {
   T label;
   model->GetDescriptor().ExtractData(label);

   const Vec4 size {
      label.mFont->GetAtlasSize(),
      label.mFont->GetAtlasSize()
   };

   TMany<Sampler2> data;
   data.Reserve(VertexCount * label.mText.GetCount());

   for (auto& c : label.mText) {
      if (IsSpace(c))
         continue;

      const auto uv = Vec4(label.mFont->GetGlyph(c).mRect) / size;
      for (auto& v : GlyphVertices)
         data << uv.xy() + v * uv.zw();
   }

   model->template Commit<Tags::Sampler>(Abandon(data));
}

GENERATE() Materials(Mesh*) {
   TODO();
}

GENERATE() Instances(Mesh*) {
   TODO();
}

#undef GENERATE