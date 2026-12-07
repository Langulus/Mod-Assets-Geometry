///                                                                           
/// Langulus::Module::Art::Geometry                                           
/// Copyright (c) 2016 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/CppAPI/Mesh.hpp>
#include <Langulus/Math/Tags.hpp>
#include <Langulus/Testing.hpp>
#include <Langulus/Allocator.hpp>
#include <Langulus/Primitives/TBox.hpp>
#include <array>

using namespace Langulus;
using Things::Thing;


SCENARIO("Loading non-existent file") {
   static MemoryState memoryState;

   GIVEN("Init and shutdown cycles") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         // Create root entity                                          
         auto root = Thing::Root<false>(
            "FileSystem",
            "AssetsGeometry"
         );

         WHEN("The mesh is created via abstractions") {
            REQUIRE_THROWS(root.CreatePart<Things::Mesh>("nonexistent.obj"));
            REQUIRE(root.GetParts().IsEmpty());
         }
         
      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         WHEN("The mesh is created via tokens") {
            REQUIRE_THROWS(root.CreatePartToken("Mesh", "nonexistent.obj"));
            REQUIRE(root.GetParts().IsEmpty());
         }
      #endif

      }
      REQUIRE(memoryState.Assert());
      REQUIRE_FALSE(Allocator::CollectGarbage());
   }
}

SCENARIO("Mesh creation") {
   static MemoryState memoryState;

   GIVEN("Init and shutdown cycles") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         // Create root entity                                          
         auto root = Thing::Root<false>(
            "FileSystem",
            "AssetsGeometry"
         );

         WHEN("The mesh is created via abstractions") {
            auto producedMesh = root.CreatePart<Things::Mesh>(Math::Box2 {});

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(producedMesh.GetCount() == 1);
            REQUIRE(producedMesh.CastsTo<Things::Mesh>(1));
            REQUIRE(producedMesh.IsSparse());
            REQUIRE(root.GetParts().GetCount() == 1);

            THEN("Generate a LOD level, that should be the same") {
               auto sameMesh = producedMesh.As<Things::Mesh>().GetLOD({});
               root.DumpHierarchy();

               REQUIRE(sameMesh == producedMesh.As<Things::Mesh*>());
            }
         }
         
      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         WHEN("The mesh is created via tokens") {
            auto producedMesh = root.CreatePartToken("Mesh", Math::Box2 {});

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(producedMesh.GetCount() == 1);
            REQUIRE(producedMesh.CastsTo<Things::Mesh>());
            REQUIRE(producedMesh.IsSparse());
            REQUIRE(root.GetParts().GetCount() == 1);
         }
      #endif

      }
      REQUIRE(memoryState.Assert());
      REQUIRE_FALSE(Allocator::CollectGarbage());
   }
}

SCENARIO("Loading OBJ file") {
   static MemoryState memoryState;

   GIVEN("Init and shutdown cycles") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         // Create root entity                                          
         auto root = Thing::Root<false>(
            "FileSystem",
            "AssetsGeometry",
            "AssetsImages"
         );

         WHEN("The mesh is created via abstractions") {
            auto producedMesh = root.CreatePart<Things::Mesh>("maxwell/maxwell.obj");

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(producedMesh.GetCount() == 1);
            REQUIRE(producedMesh.CastsTo<Things::Mesh>(1));
            REQUIRE(producedMesh.IsSparse());
            const auto& view = producedMesh.As<Things::Mesh>().GetView();
            REQUIRE(view.mPrimitiveCount == 608);
            REQUIRE(view.mIndexCount == 1824);
            REQUIRE(root.GetParts().GetCount() == 1);
         }

      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         WHEN("The mesh is created via tokens") {
            auto producedMesh = root.CreatePartToken("Mesh", "maxwell/maxwell.obj");

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(producedMesh.GetCount() == 1);
            REQUIRE(producedMesh.CastsTo<Things::Mesh>());
            REQUIRE(producedMesh.IsSparse());
            REQUIRE(root.GetParts().GetCount() == 1);
         }
      #endif

      }
      REQUIRE(memoryState.Assert());
      REQUIRE_FALSE(Allocator::CollectGarbage());
   }
}

SCENARIO("Iterating OBJ vertices with separate index streams") {
   auto root = Thing::Root<false>("FileSystem", "AssetsGeometry");
   auto producedMesh = root.CreatePart<Things::Mesh>("separate-indices.obj");
   const auto& mesh = producedMesh.As<Things::Mesh>();

   const std::array<Math::Vec3, 12> positions {{
      {0, 0, 1}, {1, 0, 0}, {0, 1, 0},
      {1, 0, 0}, {0, 1, 0}, {0, 0, 1},
      {0, 0, 1}, {0, 1, 0}, {1, 0, 0},
      {1, 0, 0}, {0, 0, 1}, {0, 1, 0}
   }};
   const std::array<Math::Vec3, 12> normals {{
      {0, 0, 1}, {0, 1, 0}, {0, 0, 1},
      {0, 1, 0}, {0, 0, 1}, {0, 1, 0},
      {0, 1, 0}, {0, 1, 0}, {0, 0, 1},
      {0, 0, 1}, {0, 0, 1}, {0, 0, 1}
   }};
   const std::array<Math::Vec2, 12> texcoords {{
      {0.3f, 0.4f}, {0.5f, 0.6f}, {0.1f, 0.2f},
      {0, 0}, {0, 0}, {0, 0},
      {0.5f, 0.6f}, {0.3f, 0.4f}, {0.1f, 0.2f},
      {0.1f, 0.2f}, {0.3f, 0.4f}, {0.5f, 0.6f}
   }};
   const std::array<Math::Vec3, 12> colors {{
      {0.75f, 0.5f, 0.25f}, {0.25f, 0.5f, 0.75f}, {1, 1, 1},
      {0.25f, 0.5f, 0.75f}, {1, 1, 1}, {0.75f, 0.5f, 0.25f},
      {0.75f, 0.5f, 0.25f}, {1, 1, 1}, {0.25f, 0.5f, 0.75f},
      {0.25f, 0.5f, 0.75f}, {0.75f, 0.5f, 0.25f}, {1, 1, 1}
   }};
   size_t i = 0;
   const auto count = mesh.ForEachVertex(
      [&](Tags::Place const& p, Tags::Aim const& n, Tags::Sampler const& t,
          Tags::Color const& c) {
         REQUIRE(i < positions.size());
         REQUIRE(p);
         REQUIRE(n);
         REQUIRE(t);
         REQUIRE(c);
         REQUIRE(*p.GetRawAs<Math::Vec3>() == positions[i]);
         REQUIRE(*n.GetRawAs<Math::Vec3>() == normals[i]);
         REQUIRE(*t.GetRawAs<Math::Vec2>() == texcoords[i]);
         REQUIRE(*c.GetRawAs<Math::Vec3>() == colors[i]);
         ++i;
      }
   );
   REQUIRE(count == positions.size());
   REQUIRE(i == positions.size());
}
