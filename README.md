# glTFRuntimeKTX2
KTX2 textures support for glTFRuntime

## Usage

Just clone the plugin code to your project Plugins/ directory.

It will automatically register as a texture processor in glTFRuntime

## Status

Currently windows/linux x86_64, mac arm64 and android arm64-v8a/x86_64 are supported

The bundled libktx is version 4.4.2 (https://github.com/KhronosGroup/KTX-Software). The Android libraries are built from source with 16KB page alignment (required by Google Play for Android 15+)

## GPU compressed textures

Enable `bLoadMipMaps` in the MaterialsConfig to keep KTX2 textures compressed on the GPU (with all of their mips):

* Basis Universal textures (ETC1S and UASTC) are transcoded to the best format supported by the GPU: BC7 on desktop, ASTC 4x4 on mobile (ETC2 and BC1/BC3 are used as fallbacks)
* textures already stored in a GPU format (BC1-7, ETC2, ASTC, RGBA8) are uploaded as they are, without transcoding
* `ForcePixelFormat` in the ImagesConfig allows choosing the transcoding target (PF_B8G8R8A8, PF_DXT1, PF_DXT5, PF_BC4, PF_BC5, PF_BC7, PF_ETC2_RGB, PF_ETC2_RGBA, PF_ASTC_4x4)
* on mobile, normal maps are always uncompressed, as glTFRuntime needs to swizzle their pixels

When `bLoadMipMaps` is disabled, textures are decoded to uncompressed BGRA8 pixels
