///                                                                           
/// Langulus::Module::Art::Geometry                                           
/// Copyright (c) 2016 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "MeshLibrary.hpp"
#include "Export.hpp"
#include <Langulus/Math/Export.hpp>

#include <Langulus/Annies/Functional/Deepen.hpp>
#include <Langulus/Annies/Functional/ForEach.hpp>
#include <Langulus/Annies/Functional/Compare.hpp>

LANGULUS_DEFINE_MODULE(
   MeshLibrary, 9, "AssetsGeometry",
   "Mesh reader, writer and generator", "",
   MeshLibrary, Mesh, Tags::Tesselation
)


/// Module construction                                                       
///   @param runtime the runtime that owns the module                         
///   @param desc instructions for configuring the module                     
MeshLibrary::MeshLibrary(Runtime* runtime, Neat const& desc)
   : Downcastable {this}
   , Module       {runtime} {
   VERBOSE_MESHES("Initializing...");

   // Register types                                                    
   Math::RegisterNumbers();
   Math::RegisterVectors();
   Math::RegisterRanges();

   RegisterMeshes();

   // Extract mesh folder, if any                                       
   // LOCAL (not upstream): ExtractDataAs() resets the output even when the
   // descriptor has no path, so the default folder became "" and          
   // GetFolder threw "Can't interface empty directory path"               
   Path repo = "assets/meshes";
   Path custom;
   if (not desc.ExtractTag<Tags::Name, Tags::Path>(custom))
      desc.ExtractDataAs(custom);
   if (custom)
      repo = Move(custom);

   try {
      mFolder = GetRuntime()->GetFolder(repo);
   }
   catch (...) {
      Logger::Warning(this,
         "Can't access mesh art library folder `", repo,
         "` - either folder is missing, or there's probably "
         "no file system module available. "
         "Mesh reading/writing won't be available, "
         "but you can still generate meshes"
      );
   }

   VERBOSE_MESHES("Initialized");
}

/// First stage destruction                                                   
void MeshLibrary::Teardown() {
   mMeshes.Teardown();
   mFolder.Reset();
}

/// Create/destroy meshes                                                     
///   @param verb the creation/destruction verb                               
void MeshLibrary::Create(Verb& verb) {
   Recipe request;
   verb.ForEachDeep(
      [&request](Recipe const& recipe) {
         // For each recipe...                                          
         if (not recipe.GetTarget().CastsTo(MetaDataOf<Things::Mesh>()))
            return;
         request = recipe;
      },
      [&request](RTTI::DMeta const& type) {
         // For each type...                                            
         if (not type or not type.CastsTo(MetaDataOf<Things::Mesh>()))
            return;
         request = Recipe::Of(type);
      }
   );

   if (not request.GetTarget())
      return;

   // Mesh descriptor might be partial, so we attempt to autocomplete it
   // with default tags, provided by the desired generator. This        
   // ensures, that partial requests can match other partial requests,  
   // if they end up the same after the implicit tags are considered    
   // It's like an additional level of normalization over Neat          
   // LOCAL (not upstream): Mesh::AutocompleteDescriptor rewrites the request
   // with Recipe::Set, whose Compose replaces the existing contents on wip
   // (the primitive and the parent tag are lost). Autocompletion only serves
   // normalization, so create directly from the original request; missing
   // view properties get defaults in Mesh::FromDescriptor.
   mMeshes.Create(this, verb);
}