#pragma once

#include "B3DPrerequisites.h"
#include "Reflection/B3DRTTIType.h"
#include "Resources/B3DResources.h"
#include "Resources/B3DPackage.h"
#include "Resources/B3DPackageManager.h"
#include "Audio/B3DAudioClip.h"
#include "Audio/B3DAudioClipImportOptions.h"
#include "Mesh/B3DMesh.h"
#include "Importer/B3DImporter.h"
#include "Importer/B3DMeshImportOptions.h"
#include "Importer/B3DTextureImportOptions.h"
#include "B3DExampleConfig.h"
#include "Text/B3DFontImportOptions.h"
#include "FileSystem/B3DFileSystem.h"
#include "Input/B3DVirtualInput.h"
#include "Material/B3DShaderRegistry.h"
#include "Resources/B3DBuiltinResources.h"
#include "Material/B3DShader.h"
#include "2D/B3DSpriteMaterial.h"

namespace b3d
{
	/** A list of mesh assets provided with the example projects. */
	enum class ExampleMesh
	{
		Cerberus
	};

	/** A list of skeletal mesh assets (a mesh and its animation clips, imported from one file) provided with the example projects. */
	enum class ExampleSkeletalMesh
	{
		MechDrone
	};

	/** A list of texture assets provided with the example projects. */
	enum class ExampleTexture
	{
		EnvironmentPaperMill,
		GUIBansheeIcon,
		DroneAlbedo,
		DroneNormal,
		DroneRoughness,
		DroneMetalness,
		GridPattern,
		GridPattern2,
		EnvironmentDaytime,
		EnvironmentRathaus,
		CerberusAlbedo,
		CerberusNormal,
		CerberusRoughness,
		CerberusMetalness,
		ParticleSmoke,
		DecalAlbedo,
		DecalNormal
	};

	/** Describes how a texture asset should be interpreted when it is imported. */
	enum class ExampleTextureType
	{
		/** Standard color texture stored in sRGB (gamma) space. Imported using the BC3 format. */
		Default,
		/** Standard data texture stored in linear space (e.g. roughness or metalness). Imported using the BC3 format. */
		Linear,
		/** Tangent-space normal map. Imported using the two-channel BC5 format. */
		NormalMap,
		/** High dynamic range image. Imported as a HDR cubemap using the BC6H format. */
		HDRI,
		/** Color texture displayed by the GUI. Imported using the BC3 format, in the color space GUI composites in (gamma space by default). */
		GUI
	};

	/** A list of shader assets provided with the example projects. */
	enum class ExampleShader
	{
		CustomVertex,
		CustomDeferredSurface,
		CustomDeferredLighting,
		CustomForward
	};

	/** A list of font assets provided with the example projects. */
	enum class ExampleFont
	{
		SegoeUILight,
		SegoeUISemiBold
	};

	/** A list of assets without a speccific type provided with the example projects. */
	enum class ExampleResource
	{
		VectorField
	};

	/** Various helper functionality used throught the examples. */
	class ExampleFramework
	{
	public:
		/** Contains a location in which the asset is located in (folder) and the name of the asset. */
		struct AssetFolderAndName
		{
			AssetFolderAndName(const Path& folder, const String& name)
				: Folder(folder), Name(name)
			{ }

			Path Folder;
			String Name;
		};

		/** Virtual path prefix that may be used for accessing all resources managed by this class. */
		static constexpr const char* kVirtualPathPrefix = "/B3D/ExampleData/";

		/** Returns the absolute path to the folder containing the example data. */
		static const Path& GetDataPath()
		{
			static Path path = FindDataPath();
			return path;
		}

		/** Loads all packages containing example data. */
		static void LoadPackages()
		{
			GetPackageManager().LoadPackages(GetDataPath(), true, kVirtualPathPrefix, true);
		}

		/** Loads a BSL shader from the example data Shaders folder, by file name (e.g. "MyShader.bsl"). */
		static HShader LoadShader(const String& fileName)
		{
			const Path shaderPath = Path::Combine(GetDataPath(), "Shaders/", fileName);
			const TShared<Shader> shader = ShaderRegistry::Instance().GetOrCompileShader<false>(
				shaderPath, BuiltinResources::kBuiltinShaderCachePrefix, ShaderDefines());

			if(shader == nullptr)
				return HShader();

			return B3DStaticResourceCast<Shader>(GetResources().CreateResourceHandle(shader));
		}

		/** Registers a common set of keys/buttons that are used for controlling the examples. */
		static void SetupInputConfig()
		{
			// Register input configuration
			// bsf allows you to use VirtualInput system which will map input device buttons and axes to arbitrary names,
			// which allows you to change input buttons without affecting the code that uses it, since the code is only
			// aware of the virtual names.  If you want more direct input, see Input class.
			auto inputConfig = GetVirtualInput().GetConfiguration();

			// Camera controls for buttons (digital 0-1 input, e.g. keyboard or gamepad button)
			inputConfig->RegisterButton("Forward", ButtonCode::W);
			inputConfig->RegisterButton("Back", ButtonCode::S);
			inputConfig->RegisterButton("Left", ButtonCode::A);
			inputConfig->RegisterButton("Right", ButtonCode::D);
			inputConfig->RegisterButton("Forward", ButtonCode::ArrowUp);
			inputConfig->RegisterButton("Back", ButtonCode::ArrowDown);
			inputConfig->RegisterButton("Left", ButtonCode::ArrowLeft);
			inputConfig->RegisterButton("Right", ButtonCode::ArrowRight);
			inputConfig->RegisterButton("FastMove", ButtonCode::LeftShift);
			inputConfig->RegisterButton("RotateObj", ButtonCode::MouseLeft);
			inputConfig->RegisterButton("RotateCam", ButtonCode::MouseRight);

			// Camera controls for axes (analog input, e.g. mouse or gamepad thumbstick)
			// These return values in [-1.0, 1.0] range.
			inputConfig->RegisterAxis("Horizontal", VirtualAxisCreateInformation((u32)InputAxis::MouseX));
			inputConfig->RegisterAxis("Vertical", VirtualAxisCreateInformation((u32)InputAxis::MouseY));
		}

		/**
		 * Loads one of the builtin mesh assets. If the asset doesn't exist, the mesh will be re-imported from the source
		 * file, and then saved so it can be loaded on the next call to this method.
		 *
		 * Use the 'scale' parameter to control the size of the mesh. Note this option is only relevant when a mesh is
		 * being imported (i.e. when the asset file is missing).
		 */
		static HMesh LoadMesh(ExampleMesh type, float scale = 1.0f)
		{
			// Map from the enum to the actual file path
			static AssetFolderAndName assetPaths[] = {
				AssetFolderAndName("Cerberus/", "Cerberus.FBX")
			};

			const AssetFolderAndName& assetFolderAndName = assetPaths[(u32)type];
			const Path& virtualAssetPath = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder, assetFolderAndName.Name);

			// Attempt to load the previously processed asset
			if(GetResources().Exists(virtualAssetPath))
				return GetResources().Load<Mesh>(virtualAssetPath, ResourceLoadOptions(false));
			else // Mesh file doesn't exist, import from the source file.
			{
				// When importing you may specify optional import options that control how is the asset imported.
				const Path& sourceAssetPath = Path::Combine(GetDataPath(), assetFolderAndName.Folder, assetFolderAndName.Name);
				TShared<ImportOptions> meshImportOptions = Importer::Instance().CreateImportOptions(sourceAssetPath);

				// B3DRTTIIsOfType checks if the import options are of valid type, in case the provided path is pointing to a
				// non-mesh resource. This is similar to dynamic_cast but uses Banshee internal RTTI system for type checking.
				if(B3DRTTIIsOfType<MeshImportOptions>(meshImportOptions))
				{
					MeshImportOptions* importOptions = static_cast<MeshImportOptions*>(meshImportOptions.get());

					importOptions->ImportScale = scale;
				}

				HMesh mesh = GetImporter().Import<Mesh>(sourceAssetPath, meshImportOptions);

				// Save for later use, so we don't have to import on the next run.
				ResourceSaveOptions resourceSaveOptions;
				resourceSaveOptions.VirtualPathPrefix = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder);

				GetResources().SaveAsSinglePackage(mesh, Path::Combine(GetDataPath(), assetFolderAndName.Folder), assetFolderAndName.Name, resourceSaveOptions);
				return mesh;
			}
		}

		/**
		 * Loads one of the builtin skeletal meshes: the mesh together with every animation clip stored in its source file.
		 * If the asset doesn't exist, the skeletal mesh will be re-imported from the source file with skin and animation
		 * data, and then saved so it can be loaded on the next call to this method.
		 */
		static TShared<MultiResource> LoadSkeletalMesh(ExampleSkeletalMesh type)
		{
			// Map from the enum to the actual file path
			static AssetFolderAndName assetPaths[] = {
				AssetFolderAndName("MechDrone/", "Drone.FBX")
			};

			const AssetFolderAndName& assetFolderAndName = assetPaths[(u32)type];

			// All sub-resources of the skeletal mesh live in a virtual folder named after the source file, so it can be
			// found again by enumerating that folder, without knowing the sub-resource names up front.
			const Path& virtualFolderPath = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder, assetFolderAndName.Name + "/");

			// Collect the paths first, since resources must not be loaded while the package is locked for enumeration
			Vector<Path> virtualPaths;
			GetPackageManager().EnumerateResourceMetaData(virtualFolderPath,
				[&virtualPaths](const Path& virtualPath, const PackageResourceMetaData&) { virtualPaths.push_back(virtualPath); });

			// Attempt to load the previously processed asset
			if(!virtualPaths.empty())
			{
				TShared<MultiResource> skeletalMesh = B3DMakeShared<MultiResource>();
				for(const Path& virtualPath : virtualPaths)
					skeletalMesh->Entries.push_back({ virtualPath.GetFilename(true), GetResources().Load(virtualPath, ResourceLoadOptions(false)) });

				return skeletalMesh;
			}
			else // Skeletal mesh package doesn't exist, import from the source file.
			{
				const Path& sourceAssetPath = Path::Combine(GetDataPath(), assetFolderAndName.Folder, assetFolderAndName.Name);

				// Import the skeleton and the skin as well as the animation clips, not just the mesh geometry
				TShared<MeshImportOptions> importOptions = MeshImportOptions::Create();
				importOptions->ImportSkin = true;
				importOptions->ImportAnimation = true;

				TShared<MultiResource> skeletalMesh = GetImporter().ImportAll(sourceAssetPath, importOptions);

				// Save all sub-resources into a single package for later use, so we don't have to import on the next run.
				const TShared<Package> package = Package::Create(assetFolderAndName.Name);
				for(const SubResource& entry : skeletalMesh->Entries)
				{
					package->AddResource(Path::Combine(assetFolderAndName.Name + "/", entry.Name), entry.Value);

					// A package saves a mesh without its vertices, which are stored as streaming data
					if(IStreamable* const streamable = entry.Value->AsInterface<IStreamable>())
					{
						StreamingData::AddToPackages(*package, entry.Value.GetId(), streamable->CreateStreamingData({}), *package,
							Path(assetFolderAndName.Name + ".StreamingData/" + entry.Name));
					}
				}

				PackageManagerSavePackageOptions saveOptions;
				saveOptions.VirtualPathPrefix = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder);

				const Path& packagePath = Path::Combine(GetDataPath(), assetFolderAndName.Folder, assetFolderAndName.Name + Package::kPackageExtension);
				GetPackageManager().SavePackage(package, packagePath, saveOptions);
				return skeletalMesh;
			}
		}

		/**
		 * Loads one of the builtin texture assets. If the asset doesn't exist, the texture will be re-imported from the
		 * source file, and then saved so it can be loaded on the next call to this method.
		 *
		 * Use 'textureType' to control how the texture is interpreted when imported - this determines the color space, the
		 * compressed format and whether the texture is treated as a HDR cubemap (see ExampleTextureType). If
		 * 'generateMipmaps' is true, mip-map levels will be generated. Note these options are only relevant when a texture
		 * is being imported (i.e. when the asset file is missing).
		 */
		static HTexture LoadTexture(ExampleTexture type, ExampleTextureType textureType = ExampleTextureType::Default,
			bool generateMipmaps = true)
		{
			// Map from the enum to the actual file path
			static AssetFolderAndName assetPaths[] = {
				AssetFolderAndName("Environments/", "PaperMill_E_3k.hdr"),
				AssetFolderAndName("GUI/", "BansheeIcon.png"),
				AssetFolderAndName("MechDrone/", "Drone_diff.jpg"),
				AssetFolderAndName("MechDrone/", "Drone_normal.jpg"),
				AssetFolderAndName("MechDrone/", "Drone_rough.jpg"),
				AssetFolderAndName("MechDrone/", "Drone_metal.jpg"),
				AssetFolderAndName("Grid/", "GridPattern.png"),
				AssetFolderAndName("Grid/", "GridPattern2.png"),
				AssetFolderAndName("Environments/", "daytime.hdr"),
				AssetFolderAndName("Environments/", "rathaus.hdr"),
				AssetFolderAndName("Cerberus/", "Cerberus_A.tga"),
				AssetFolderAndName("Cerberus/", "Cerberus_N.tga"),
				AssetFolderAndName("Cerberus/", "Cerberus_R.tga"),
				AssetFolderAndName("Cerberus/", "Cerberus_M.tga"),
				AssetFolderAndName("Particles/", "Smoke.png"),
				AssetFolderAndName("Decal/", "DecalAlbedo.png"),
				AssetFolderAndName("Decal/", "DecalNormal.png"),
			};

			const AssetFolderAndName& assetFolderAndName = assetPaths[(u32)type];
			const Path& virtualAssetPath = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder, assetFolderAndName.Name);

			// Attempt to load the previously processed asset
			if(GetResources().Exists(virtualAssetPath))
				return GetResources().Load<Texture>(virtualAssetPath, ResourceLoadOptions(false));
			else // Texture file doesn't exist, import from the source file.
			{
				// When importing you may specify optional import options that control how is the asset imported.
				const Path& sourceAssetPath = Path::Combine(GetDataPath(), assetFolderAndName.Folder, assetFolderAndName.Name);
				TShared<ImportOptions> textureImportOptions = Importer::Instance().CreateImportOptions(sourceAssetPath);

				// B3DRTTIIsOfType checks if the import options are of valid type, in case the provided path is pointing to a
				// non-texture resource. This is similar to dynamic_cast but uses Banshee internal RTTI system for type checking.
				if(B3DRTTIIsOfType<TextureImportOptions>(textureImportOptions))
				{
					TextureImportOptions* importOptions = static_cast<TextureImportOptions*>(textureImportOptions.get());

					// Generate a full mip-map chain if requested
					importOptions->GenerateMips = generateMipmaps;

					// Color textures live in sRGB (gamma) space and the system needs to know about it. GUI composited in gamma space is the exception, as it uses texture values as-is.
					importOptions->SRgb = textureType == ExampleTextureType::Default || (textureType == ExampleTextureType::GUI && gGuiUseLinearColorSpace);

					// Ensures we can save the texture contents
					importOptions->CpuCached = true;

					// HDR images are imported as cubemaps, assuming the source is a panorama
					importOptions->Cubemap = textureType == ExampleTextureType::HDRI;
					importOptions->CubemapSourceType = CubemapSourceType::Cylindrical;

					// Pick a compressed format suited to the texture's contents
					switch(textureType)
					{
					case ExampleTextureType::NormalMap:
						importOptions->Format = PF_BC5;
						break;
					case ExampleTextureType::HDRI:
						// Floating point format usable for HDR data
						importOptions->Format = PF_BC6H;
						break;
					default:
						importOptions->Format = PF_BC3;
						break;
					}
				}

				// Import texture with specified import options
				HTexture texture = GetImporter().Import<Texture>(sourceAssetPath, textureImportOptions);

				// Save for later use, so we don't have to import on the next run.
				ResourceSaveOptions resourceSaveOptions;
				resourceSaveOptions.VirtualPathPrefix = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder);

				GetResources().SaveAsSinglePackage(texture, Path::Combine(GetDataPath(), assetFolderAndName.Folder), assetFolderAndName.Name, resourceSaveOptions);
				return texture;
			}
		}

		/**
		 * Loads one of the builtin shader assets. If the asset doesn't exist, the shader will be re-imported from the
		 * source file, and then saved so it can be loaded on the next call to this method.
		 */
		static HShader LoadShader(ExampleShader type)
		{
			// Map from the enum to the actual file path. Note these are on purpose in a sub-folder, so they are not picked up by the shader cook tool (they do not currently compile as the CustomMaterials example is deprecated).
			static AssetFolderAndName assetPaths[] = {
				AssetFolderAndName("Shaders/CustomMaterials/", "CustomVertex.bsl"),
				AssetFolderAndName("Shaders/CustomMaterials/", "CustomDeferredSurface.bsl"),
				AssetFolderAndName("Shaders/CustomMaterials/", "CustomDeferredLighting.bsl"),
				AssetFolderAndName("Shaders/CustomMaterials/", "CustomForward.bsl"),
			};

			const AssetFolderAndName& assetFolderAndName = assetPaths[(u32)type];
			const Path& virtualAssetPath = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder, assetFolderAndName.Name);

			// Attempt to load the previously processed asset
			if(GetResources().Exists(virtualAssetPath))
				return GetResources().Load<Shader>(virtualAssetPath, ResourceLoadOptions(false));
			else // Shader file doesn't exist, import from the source file.
			{
				const Path& sourceAssetPath = Path::Combine(GetDataPath(), assetFolderAndName.Folder, assetFolderAndName.Name);
				HShader shader = GetImporter().Import<Shader>(sourceAssetPath);

				// Save for later use, so we don't have to import on the next run.
				ResourceSaveOptions resourceSaveOptions;
				resourceSaveOptions.VirtualPathPrefix = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder);

				GetResources().SaveAsSinglePackage(shader, Path::Combine(GetDataPath(), assetFolderAndName.Folder), assetFolderAndName.Name, resourceSaveOptions);
				return shader;
			}
		}

		/**
		 * Loads one of the builtin font assets. If the asset doesn't exist, the font will be re-imported from the
		 * source file, and then saved so it can be loaded on the next call to this method.
		 */
		static HFont LoadFont(ExampleFont type)
		{
			// Map from the enum to the actual file path
			static AssetFolderAndName assetPaths[] = {
				AssetFolderAndName("GUI/", "segoeuil.ttf"),
				AssetFolderAndName("GUI/", "seguisb.ttf")
			};

			const AssetFolderAndName& assetFolderAndName = assetPaths[(u32)type];
			const Path& virtualAssetPath = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder, assetFolderAndName.Name);

			// Attempt to load the previously processed asset
			if(GetResources().Exists(virtualAssetPath))
				return GetResources().Load<Font>(virtualAssetPath, ResourceLoadOptions(false));
			else // Font file doesn't exist, import from the source file.
			{
				const Path& sourceAssetPath = Path::Combine(GetDataPath(), assetFolderAndName.Folder, assetFolderAndName.Name);

				// When importing you may specify optional import options that control how is the asset imported.
				TShared<FontImportOptions> fontImportOptions = FontImportOptions::Create();
				HFont font = GetImporter().Import<Font>(sourceAssetPath, fontImportOptions);

				// Save for later use, so we don't have to import on the next run.
				ResourceSaveOptions resourceSaveOptions;
				resourceSaveOptions.VirtualPathPrefix = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder);

				GetResources().SaveAsSinglePackage(font, Path::Combine(GetDataPath(), assetFolderAndName.Folder), assetFolderAndName.Name, resourceSaveOptions);
				return font;
			}
		}

		/**
		 * Loads an audio clip from the example data Audio folder, by file name (e.g. "MySound.wav"). If the clip doesn't exist, it will be
		 * imported from the source file using the provided options, and then saved so it can be loaded on the next call to this method.
		 */
		static HAudioClip LoadAudioClip(const String& fileName, const TShared<AudioClipImportOptions>& importOptions)
		{
			const Path folder("Audio/");
			const Path virtualAssetPath = Path::Combine(kVirtualPathPrefix, folder, fileName);

			// Attempt to load the previously processed asset
			if(GetResources().Exists(virtualAssetPath))
				return GetResources().Load<AudioClip>(virtualAssetPath, ResourceLoadOptions(false));

			// Audio file wasn't processed yet, import from the source file
			const HAudioClip audioClip = GetImporter().Import<AudioClip>(Path::Combine(GetDataPath(), folder, fileName), importOptions);
			if(audioClip == nullptr)
			{
				B3D_LOG(Error, LogUncategorized, "Audio clip '{0}' has no package and cannot be imported. Run the example on a platform with importers first.", fileName);
				return audioClip;
			}

			// Save for later use, so we don't have to import on the next run.
			ResourceSaveOptions resourceSaveOptions;
			resourceSaveOptions.VirtualPathPrefix = Path::Combine(kVirtualPathPrefix, folder);

			GetResources().SaveAsSinglePackage(audioClip, Path::Combine(GetDataPath(), folder), fileName, resourceSaveOptions);
			return audioClip;
		}

		/**
		 * Loads one of the builtin non-specific assets. If the asset doesn't exist, it will be re-imported from the
		 * source file, and then saved so it can be loaded on the next call to this method.
		 */
		template <class T>
		static TResourceHandle<T> LoadResource(ExampleResource type)
		{
			// Map from the enum to the actual file path
			static AssetFolderAndName assetPaths[] = {
				AssetFolderAndName("Particles/", "VectorField.fga")
			};

			const AssetFolderAndName& assetFolderAndName = assetPaths[(u32)type];
			const Path& virtualAssetPath = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder, assetFolderAndName.Name);

			// Attempt to load the previously processed asset
			TResourceHandle<T> resource = GetResources().Load<T>(virtualAssetPath, ResourceLoadOptions(false));
			if(resource == nullptr) // Shader file doesn't exist, import from the source file.
			{
				const Path& sourceAssetPath = Path::Combine(GetDataPath(), assetFolderAndName.Folder, assetFolderAndName.Name);
				resource = GetImporter().Import<T>(sourceAssetPath);

				// Save for later use, so we don't have to import on the next run.
				ResourceSaveOptions resourceSaveOptions;
				resourceSaveOptions.VirtualPathPrefix = Path::Combine(kVirtualPathPrefix, assetFolderAndName.Folder);

				GetResources().SaveAsSinglePackage(resource, Path::Combine(GetDataPath(), assetFolderAndName.Folder), assetFolderAndName.Name, resourceSaveOptions);
			}

			return resource;
		}

	private:
		/** Locates the example data folder. See GetDataPath(). */
		static Path FindDataPath()
		{
			// Next to the executable (packaged builds).
			Path path = FileSystem::GetExecutableFolderPath() + Path("ExampleData/");
			if(FileSystem::Exists(path))
				return path;

			// The example source tree (development builds)
			return FileSystem::ResolveSourceTreePath(Path(EXAMPLE_DATA_PATH));
		}
	};

} // namespace b3d
