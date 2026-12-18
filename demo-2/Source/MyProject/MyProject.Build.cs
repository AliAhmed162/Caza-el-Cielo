// ============================================================================
// MyProject.Build.cs — Unreal Build Tool (UBT) Module Configuration
// Project: Caza el Cielo ("Hunt the Sky") | Unreal Engine 5.8
//
// Declares the Unreal Engine runtime libraries (modules) linked into our C++
// game module: core math/types, UObject reflection, actor/rendering engine,
// keyboard/mouse input, Slate/UMG HUD support, and Niagara particle VFX.
// ============================================================================

using UnrealBuildTool;

public class MyProject : ModuleRules
{
	public MyProject(ReadOnlyTargetRules Target) : base(Target)
	{
		// Use explicit/shared precompiled headers for faster C++ compilation
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Core Unreal Engine modules required by Caza el Cielo
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",        // Fundamental types (FVector, FRotator, FString, TArray, FMath)
			"CoreUObject", // UObject reflection, UCLASS/UPROPERTY/UFUNCTION, garbage collection
			"Engine",      // World, Actors, Components, Physics raycasts, Rendering, Audio, HUD Canvas
			"InputCore",   // Hardware key definitions (EKeys::W, MouseX, SpaceBar, etc.)
			"Slate",       // Low-level UI framework used under the hood by HUD & widgets
			"SlateCore",   // Core Slate styling, fonts, and geometry primitives
			"UMG",         // Unreal Motion Graphics UI module
			"Niagara"      // GPU-accelerated particle VFX (drone dissolve explosion)
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
