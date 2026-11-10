// Copyright Roberto De Ioris

#include "glTFRuntimeKTX2.h"
#include "glTFRuntimeParser.h"
THIRD_PARTY_INCLUDES_START
#include <ktx.h>
THIRD_PARTY_INCLUDES_END

#define LOCTEXT_NAMESPACE "FglTFRuntimeKTX2Module"

namespace glTFRuntimeKTX2
{
	// VkFormat values (from vulkan_core.h) of the formats that can be uploaded as is
	enum EVkFormat : uint32
	{
		VK_FORMAT_R8G8B8A8_UNORM = 37,
		VK_FORMAT_R8G8B8A8_SRGB = 43,
		VK_FORMAT_B8G8R8A8_UNORM = 44,
		VK_FORMAT_B8G8R8A8_SRGB = 50,
		VK_FORMAT_BC1_RGB_UNORM_BLOCK = 131,
		VK_FORMAT_BC1_RGB_SRGB_BLOCK = 132,
		VK_FORMAT_BC1_RGBA_UNORM_BLOCK = 133,
		VK_FORMAT_BC1_RGBA_SRGB_BLOCK = 134,
		VK_FORMAT_BC2_UNORM_BLOCK = 135,
		VK_FORMAT_BC2_SRGB_BLOCK = 136,
		VK_FORMAT_BC3_UNORM_BLOCK = 137,
		VK_FORMAT_BC3_SRGB_BLOCK = 138,
		VK_FORMAT_BC4_UNORM_BLOCK = 139,
		VK_FORMAT_BC5_UNORM_BLOCK = 141,
		VK_FORMAT_BC6H_UFLOAT_BLOCK = 143,
		VK_FORMAT_BC6H_SFLOAT_BLOCK = 144,
		VK_FORMAT_BC7_UNORM_BLOCK = 145,
		VK_FORMAT_BC7_SRGB_BLOCK = 146,
		VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK = 147,
		VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK = 148,
		VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK = 151,
		VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK = 152,
		VK_FORMAT_ASTC_4x4_UNORM_BLOCK = 157,
		VK_FORMAT_ASTC_4x4_SRGB_BLOCK = 158,
		VK_FORMAT_ASTC_6x6_UNORM_BLOCK = 165,
		VK_FORMAT_ASTC_6x6_SRGB_BLOCK = 166,
		VK_FORMAT_ASTC_8x8_UNORM_BLOCK = 171,
		VK_FORMAT_ASTC_8x8_SRGB_BLOCK = 172,
		VK_FORMAT_ASTC_10x10_UNORM_BLOCK = 179,
		VK_FORMAT_ASTC_10x10_SRGB_BLOCK = 180,
		VK_FORMAT_ASTC_12x12_UNORM_BLOCK = 183,
		VK_FORMAT_ASTC_12x12_SRGB_BLOCK = 184,
	};

	// 8 bit uncompressed formats are always mapped to PF_B8G8R8A8 (swapping channels when required)
	static EPixelFormat GetPixelFormatFromVkFormat(const uint32 VkFormat)
	{
		switch (VkFormat)
		{
		case VK_FORMAT_R8G8B8A8_UNORM:
		case VK_FORMAT_R8G8B8A8_SRGB:
		case VK_FORMAT_B8G8R8A8_UNORM:
		case VK_FORMAT_B8G8R8A8_SRGB:
			return EPixelFormat::PF_B8G8R8A8;
		case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
		case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
		case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
		case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
			return EPixelFormat::PF_DXT1;
		case VK_FORMAT_BC2_UNORM_BLOCK:
		case VK_FORMAT_BC2_SRGB_BLOCK:
			return EPixelFormat::PF_DXT3;
		case VK_FORMAT_BC3_UNORM_BLOCK:
		case VK_FORMAT_BC3_SRGB_BLOCK:
			return EPixelFormat::PF_DXT5;
		case VK_FORMAT_BC4_UNORM_BLOCK:
			return EPixelFormat::PF_BC4;
		case VK_FORMAT_BC5_UNORM_BLOCK:
			return EPixelFormat::PF_BC5;
		case VK_FORMAT_BC6H_UFLOAT_BLOCK:
		case VK_FORMAT_BC6H_SFLOAT_BLOCK:
			return EPixelFormat::PF_BC6H;
		case VK_FORMAT_BC7_UNORM_BLOCK:
		case VK_FORMAT_BC7_SRGB_BLOCK:
			return EPixelFormat::PF_BC7;
		case VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK:
		case VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK:
			return EPixelFormat::PF_ETC2_RGB;
		case VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK:
		case VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK:
			return EPixelFormat::PF_ETC2_RGBA;
		case VK_FORMAT_ASTC_4x4_UNORM_BLOCK:
		case VK_FORMAT_ASTC_4x4_SRGB_BLOCK:
			return EPixelFormat::PF_ASTC_4x4;
		case VK_FORMAT_ASTC_6x6_UNORM_BLOCK:
		case VK_FORMAT_ASTC_6x6_SRGB_BLOCK:
			return EPixelFormat::PF_ASTC_6x6;
		case VK_FORMAT_ASTC_8x8_UNORM_BLOCK:
		case VK_FORMAT_ASTC_8x8_SRGB_BLOCK:
			return EPixelFormat::PF_ASTC_8x8;
		case VK_FORMAT_ASTC_10x10_UNORM_BLOCK:
		case VK_FORMAT_ASTC_10x10_SRGB_BLOCK:
			return EPixelFormat::PF_ASTC_10x10;
		case VK_FORMAT_ASTC_12x12_UNORM_BLOCK:
		case VK_FORMAT_ASTC_12x12_SRGB_BLOCK:
			return EPixelFormat::PF_ASTC_12x12;
		default:
			break;
		}
		return EPixelFormat::PF_Unknown;
	}

	static bool IsRGBA8(const uint32 VkFormat)
	{
		return VkFormat == VK_FORMAT_R8G8B8A8_UNORM || VkFormat == VK_FORMAT_R8G8B8A8_SRGB;
	}

	static bool IsASTC(const uint32 VkFormat)
	{
		return VkFormat >= VK_FORMAT_ASTC_4x4_UNORM_BLOCK && VkFormat <= VK_FORMAT_ASTC_12x12_SRGB_BLOCK;
	}

	static bool GetTranscodeFormat(const EPixelFormat PixelFormat, ktx_transcode_fmt_e& TranscodeFormat)
	{
		switch (PixelFormat)
		{
		case EPixelFormat::PF_B8G8R8A8:
			TranscodeFormat = KTX_TTF_RGBA32;
			return true;
		case EPixelFormat::PF_DXT1:
			TranscodeFormat = KTX_TTF_BC1_RGB;
			return true;
		case EPixelFormat::PF_DXT5:
			TranscodeFormat = KTX_TTF_BC3_RGBA;
			return true;
		case EPixelFormat::PF_BC4:
			TranscodeFormat = KTX_TTF_BC4_R;
			return true;
		case EPixelFormat::PF_BC5:
			TranscodeFormat = KTX_TTF_BC5_RG;
			return true;
		case EPixelFormat::PF_BC7:
			TranscodeFormat = KTX_TTF_BC7_RGBA;
			return true;
		case EPixelFormat::PF_ETC2_RGB:
			TranscodeFormat = KTX_TTF_ETC1_RGB;
			return true;
		case EPixelFormat::PF_ETC2_RGBA:
			TranscodeFormat = KTX_TTF_ETC2_RGBA;
			return true;
		case EPixelFormat::PF_ASTC_4x4:
			TranscodeFormat = KTX_TTF_ASTC_4x4_RGBA;
			return true;
		default:
			break;
		}
		return false;
	}

	// glTFRuntime swizzles normal maps pixels to the LA encoding on mobile, so they cannot be block compressed
	static bool RequiresUncompressed(const FglTFRuntimeImagesConfig& ImagesConfig)
	{
		if (ImagesConfig.ForcePixelFormat == EPixelFormat::PF_B8G8R8A8)
		{
			return true;
		}
#if ENGINE_MAJOR_VERSION >= 5 && ENGINE_MINOR_VERSION >= 3 && (PLATFORM_ANDROID || PLATFORM_IOS)
		return ImagesConfig.Compression == TC_Normalmap;
#else
		return false;
#endif
	}

	// choose the best GPU format supported by the current RHI for transcoding a Basis Universal texture
	static EPixelFormat GetBestPixelFormat(const FglTFRuntimeImagesConfig& ImagesConfig, const bool bHasAlpha)
	{
		if (RequiresUncompressed(ImagesConfig))
		{
			return EPixelFormat::PF_B8G8R8A8;
		}

		ktx_transcode_fmt_e TranscodeFormat;
		if (ImagesConfig.ForcePixelFormat != EPixelFormat::PF_Unknown && GetTranscodeFormat(ImagesConfig.ForcePixelFormat, TranscodeFormat) && GPixelFormats[ImagesConfig.ForcePixelFormat].Supported)
		{
			return ImagesConfig.ForcePixelFormat;
		}

		if (GPixelFormats[EPixelFormat::PF_BC7].Supported)
		{
			return EPixelFormat::PF_BC7;
		}

		if (GPixelFormats[EPixelFormat::PF_ASTC_4x4].Supported)
		{
			return EPixelFormat::PF_ASTC_4x4;
		}

		if (!bHasAlpha && GPixelFormats[EPixelFormat::PF_ETC2_RGB].Supported)
		{
			return EPixelFormat::PF_ETC2_RGB;
		}

		if (GPixelFormats[EPixelFormat::PF_ETC2_RGBA].Supported)
		{
			return EPixelFormat::PF_ETC2_RGBA;
		}

		if (GPixelFormats[EPixelFormat::PF_DXT5].Supported)
		{
			return bHasAlpha ? EPixelFormat::PF_DXT5 : EPixelFormat::PF_DXT1;
		}

		return EPixelFormat::PF_B8G8R8A8;
	}

	// transcode (Basis Universal) or decode (ASTC) the texture to uncompressed 8 bit pixels
	static bool ConvertToUncompressed(ktxTexture2* KTX2Texture)
	{
		if (ktxTexture2_NeedsTranscoding(KTX2Texture))
		{
			return ktxTexture2_TranscodeBasis(KTX2Texture, KTX_TTF_RGBA32, 0) == KTX_SUCCESS;
		}

		if (IsASTC(KTX2Texture->vkFormat))
		{
			return ktxTexture2_DecodeAstc(KTX2Texture) == KTX_SUCCESS;
		}

		return GetPixelFormatFromVkFormat(KTX2Texture->vkFormat) == EPixelFormat::PF_B8G8R8A8;
	}
}

void FglTFRuntimeKTX2Module::StartupModule()
{
	// extract the right ImageIndex
	FglTFRuntimeParser::OnTextureImageIndex.AddLambda([](TSharedRef<FglTFRuntimeParser> Parser, TSharedRef<FJsonObject> JsonTextureObject, int64& ImageIndex)
		{
			// check for used extensions
			if (!Parser->ExtensionsUsed.Contains("KHR_texture_basisu"))
			{
				return;
			}

			ImageIndex = Parser->GetJsonExtensionObjectIndex(JsonTextureObject, "KHR_texture_basisu", "source", INDEX_NONE);
		});

	// load the mips directly in a GPU format
	FglTFRuntimeParser::OnTextureMips.AddLambda([](TSharedRef<FglTFRuntimeParser> Parser, const int32 TextureIndex, TSharedRef<FJsonObject> JsonTextureObject, TSharedRef<FJsonObject> JsonImageObject, const TArray64<uint8>& Bytes, TArray<FglTFRuntimeMipMap>& Mips, const FglTFRuntimeImagesConfig& ImagesConfig)
		{
			// skip if already processed
			if (Mips.Num() > 0)
			{
				return;
			}

			FString MimeType;

			if (!ImagesConfig.bForceAutoDetect)
			{

				// check for used extensions
				if (!Parser->ExtensionsUsed.Contains("KHR_texture_basisu"))
				{
					return;
				}

				MimeType = Parser->GetJsonObjectString(JsonImageObject, "mimeType", "");
				// skip non ktx2 mimeType (can be empty)
				if (MimeType != "" && MimeType != "image/ktx2")
				{
					return;
				}
			}

			ktxTexture2* KTX2Texture;
			KTX_error_code KTXResult;
			ktx_size_t KTX2Offset;

			KTXResult = ktxTexture2_CreateFromMemory(Bytes.GetData(), Bytes.Num(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &KTX2Texture);
			if (KTXResult != KTX_SUCCESS)
			{
				if (KTXResult != KTX_UNKNOWN_FILE_FORMAT)
				{
					Parser->AddError("FglTFRuntimeKTX2Module::StartupModule()", "Unable to load KTX2 texture");
				}
				return;
			}

			if (KTX2Texture->numLevels > 0)
			{
				EPixelFormat PixelFormat = EPixelFormat::PF_B8G8R8A8;
				if (ktxTexture2_NeedsTranscoding(KTX2Texture))
				{
					PixelFormat = glTFRuntimeKTX2::GetBestPixelFormat(ImagesConfig, ktxTexture2_GetNumComponents(KTX2Texture) > 3);
				}
				else
				{
					// the texture is already in a GPU format, upload it as is if the RHI supports it
					const EPixelFormat NativePixelFormat = glTFRuntimeKTX2::GetPixelFormatFromVkFormat(KTX2Texture->vkFormat);
					if (NativePixelFormat != EPixelFormat::PF_Unknown && GPixelFormats[NativePixelFormat].Supported && !glTFRuntimeKTX2::RequiresUncompressed(ImagesConfig))
					{
						PixelFormat = NativePixelFormat;
					}
				}

				if (PixelFormat == EPixelFormat::PF_B8G8R8A8)
				{
					if (!glTFRuntimeKTX2::ConvertToUncompressed(KTX2Texture))
					{
						Parser->AddError("FglTFRuntimeKTX2Module::StartupModule()", FString::Printf(TEXT("Unsupported KTX2 texture format (VkFormat %u)"), KTX2Texture->vkFormat));
						ktxTexture_Destroy(ktxTexture(KTX2Texture));
						return;
					}
				}
				else if (ktxTexture2_NeedsTranscoding(KTX2Texture))
				{
					ktx_transcode_fmt_e TranscodeFormat = KTX_TTF_RGBA32;
					glTFRuntimeKTX2::GetTranscodeFormat(PixelFormat, TranscodeFormat);
					KTXResult = ktxTexture2_TranscodeBasis(KTX2Texture, TranscodeFormat, 0);
					if (KTXResult != KTX_SUCCESS)
					{
						ktxTexture_Destroy(ktxTexture(KTX2Texture));
						Parser->AddError("FglTFRuntimeKTX2Module::StartupModule()", "Unable to transcode KTX2 texture");
						return;
					}
				}

				const bool bSwapRedBlue = PixelFormat == EPixelFormat::PF_B8G8R8A8 && glTFRuntimeKTX2::IsRGBA8(KTX2Texture->vkFormat);

				int32 MipWidth = KTX2Texture->baseWidth;
				int32 MipHeight = KTX2Texture->baseHeight;

				for (uint32 MipIndex = 0; MipIndex < KTX2Texture->numLevels; MipIndex++)
				{
					KTXResult = ktxTexture_GetImageOffset(ktxTexture(KTX2Texture), MipIndex, 0, 0, &KTX2Offset);
					if (KTXResult != KTX_SUCCESS)
					{
						ktxTexture_Destroy(ktxTexture(KTX2Texture));
						Parser->AddError("FglTFRuntimeKTX2Module::StartupModule()", "Unable to get KTX2 texture offset");
						return;
					}

					ktx_uint8_t* KTX2ImageData = ktxTexture_GetData(ktxTexture(KTX2Texture)) + KTX2Offset;
					const int64 ImageSize = ktxTexture_GetImageSize(ktxTexture(KTX2Texture), MipIndex);

					FglTFRuntimeMipMap Mip(TextureIndex);
					Mip.Width = MipWidth;
					Mip.Height = MipHeight;
					Mip.PixelFormat = PixelFormat;

					if (bSwapRedBlue)
					{
						for (int64 IndexR = 0; IndexR < ImageSize; IndexR += 4)
						{
							Swap(KTX2ImageData[IndexR], KTX2ImageData[IndexR + 2]);
						}
					}

					Mip.Pixels.Append(KTX2ImageData, ImageSize);

					Mips.Add(MoveTemp(Mip));

					MipWidth = FMath::Max(MipWidth / 2, 1);
					MipHeight = FMath::Max(MipHeight / 2, 1);

				}
			}

			ktxTexture_Destroy(ktxTexture(KTX2Texture));
		});

	// extract ImagePixels
	FglTFRuntimeParser::OnTexturePixels.AddLambda([](TSharedRef<FglTFRuntimeParser> Parser, TSharedRef<FJsonObject> JsonImageObject, const TArray64<uint8>& CompressedPixels, int32& Width, int32& Height, EPixelFormat& PixelFormat, TArray64<uint8>& UncompressedPixels, const FglTFRuntimeImagesConfig& ImagesConfig)
		{
			// skip if already processed
			if (UncompressedPixels.Num() > 0)
			{
				return;
			}

			// check for used extensions
			if (!Parser->ExtensionsUsed.Contains("KHR_texture_basisu"))
			{
				return;
			}

			const FString MimeType = Parser->GetJsonObjectString(JsonImageObject, "mimeType", "");
			// skip non ktx2 mimeType (can be empty)
			if (MimeType != "" && MimeType != "image/ktx2")
			{
				return;
			}

			ktxTexture2* KTX2Texture;
			KTX_error_code KTXResult;
			ktx_size_t KTX2Offset;

			KTXResult = ktxTexture2_CreateFromMemory(CompressedPixels.GetData(), CompressedPixels.Num(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &KTX2Texture);
			if (KTXResult != KTX_SUCCESS)
			{
				if (MimeType != "" || (MimeType == "" && KTXResult != KTX_UNKNOWN_FILE_FORMAT))
				{
					Parser->AddError("FglTFRuntimeKTX2Module::StartupModule()", "Unable to load KTX2 texture");
				}
				return;
			}

			if (KTX2Texture->numLevels > 0)
			{
				if (!glTFRuntimeKTX2::ConvertToUncompressed(KTX2Texture))
				{
					Parser->AddError("FglTFRuntimeKTX2Module::StartupModule()", FString::Printf(TEXT("Unable to decode KTX2 texture (VkFormat %u), enable bLoadMipMaps for uploading it directly to the GPU"), KTX2Texture->vkFormat));
					ktxTexture_Destroy(ktxTexture(KTX2Texture));
					return;
				}
				KTXResult = ktxTexture_GetImageOffset(ktxTexture(KTX2Texture), 0, 0, 0, &KTX2Offset);
				if (KTXResult != KTX_SUCCESS)
				{
					ktxTexture_Destroy(ktxTexture(KTX2Texture));
					Parser->AddError("FglTFRuntimeKTX2Module::StartupModule()", "Unable to get KTX2 texture offset");
					return;
				}

				Width = KTX2Texture->baseWidth;
				Height = KTX2Texture->baseHeight;
				PixelFormat = EPixelFormat::PF_B8G8R8A8;

				ktx_uint8_t* KTX2ImageData = ktxTexture_GetData(ktxTexture(KTX2Texture)) + KTX2Offset;

				const int64 ImageSize = Width * Height * 4;

				if (glTFRuntimeKTX2::IsRGBA8(KTX2Texture->vkFormat))
				{
					for (int64 IndexR = 0; IndexR < ImageSize; IndexR += 4)
					{
						Swap(KTX2ImageData[IndexR], KTX2ImageData[IndexR + 2]);
					}
				}
				UncompressedPixels.Append(KTX2ImageData, ImageSize);
			}

			ktxTexture_Destroy(ktxTexture(KTX2Texture));
		});
}

void FglTFRuntimeKTX2Module::ShutdownModule()
{

}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FglTFRuntimeKTX2Module, glTFRuntimeKTX2)
