// runtime/gpu/metalfx_upscaler.mm against a real Metal device, without Vulkan or a game.
//
// WHY IT EXISTS. The renderer makes the present wait for the event that Encode promises to
// signal. If Encode said "true" and committed nothing, the game would freeze; and a healthy Mac
// never takes the failure path, so no ordinary run would show it.
//
// Exit 1 = a check failed. A Mac without MetalFX skips the checks and says so.
#include "metalfx_upscaler.h"

#import <Metal/Metal.h>

#include <cstdio>
#include <vector>

static int g_bad = 0;
static void Check(bool ok, const char* what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    g_bad += !ok;
}

static id<MTLTexture> Texture(id<MTLDevice> dev, uint32_t w, uint32_t h, MTLTextureUsage usage)
{
    MTLTextureDescriptor* d =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                           width:w
                                                          height:h
                                                       mipmapped:NO];
    d.usage = usage;
    // MetalFX writes its output only to private memory; the input is filled by the CPU.
    d.storageMode = (usage & MTLTextureUsageRenderTarget) ? MTLStorageModePrivate
                                                          : MTLStorageModeShared;
    return [dev newTextureWithDescriptor:d];
}

static bool Reaches(id<MTLSharedEvent> ev, uint64_t value, int ms)
{
    for (; ms > 0 && ev.signaledValue < value; --ms)
        [NSThread sleepForTimeInterval:0.001];
    return ev.signaledValue >= value;
}

// The middle pixel of a private texture.
static uint32_t Middle(id<MTLDevice> dev, id<MTLTexture> t)
{
    id<MTLBuffer> buf = [dev newBufferWithLength:256 options:MTLResourceStorageModeShared];
    id<MTLCommandBuffer> cb = [[dev newCommandQueue] commandBuffer];
    id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
    [blit copyFromTexture:t
                     sourceSlice:0
                     sourceLevel:0
                    sourceOrigin:MTLOriginMake(t.width / 2, t.height / 2, 0)
                      sourceSize:MTLSizeMake(1, 1, 1)
                        toBuffer:buf
               destinationOffset:0
          destinationBytesPerRow:256
        destinationBytesPerImage:256];
    [blit endEncoding];
    [cb commit];
    [cb waitUntilCompleted];
    return *static_cast<const uint32_t*>(buf.contents);
}

int main()
{
    @autoreleasepool
    {
        id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
        Check(!metalfx::Supported(nullptr), "no device is not supported");
        if (!metalfx::Supported((__bridge void*)dev))
        {
            printf("SKIPPED: no MetalFX on this Mac\n");
            return g_bad ? 1 : 0;
        }
        const MTLTextureUsage outUsage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite |
                                         MTLTextureUsageRenderTarget;
        id<MTLTexture> in = Texture(dev, 1280, 720, MTLTextureUsageShaderRead);
        id<MTLTexture> out = Texture(dev, 2560, 1440, outUsage);
        const std::vector<uint32_t> grey(1280 * 720, 0xFF808080u);
        [in replaceRegion:MTLRegionMake2D(0, 0, 1280, 720)
              mipmapLevel:0
                withBytes:grey.data()
              bytesPerRow:1280 * 4];
        id<MTLSharedEvent> ev = [dev newSharedEvent];
        const auto encode = [&](id<MTLTexture> to, uint64_t wait, uint64_t signal) {
            return metalfx::Encode((__bridge void*)dev, (__bridge void*)in, 1280, 720,
                                   (__bridge void*)to, (__bridge void*)ev, wait, signal);
        };

        Check(encode(out, 1, 2), "a good size is encoded");
        Check(!Reaches(ev, 2, 100), "it waits for the frame before it");
        ev.signaledValue = 1;
        Check(Reaches(ev, 2, 5000), "then it signals");
        const uint32_t px = Middle(dev, out);
        Check((px & 0xFF) > 0x70 && (px & 0xFF) < 0x90, "the picture is in the output");

        // An output that lacks a usage the scaler needs.
        id<MTLTexture> bad = Texture(dev, 1920, 1080, MTLTextureUsageShaderRead);
        const uint64_t before = metalfx::EncodeCount();
        ev.signaledValue = 3;
        Check(!encode(bad, 3, 4), "an unusable output is refused");
        Check(metalfx::EncodeCount() == before && !Reaches(ev, 4, 200),
              "and nothing was committed: its value is never signalled");
        Check(metalfx::FailedFor(1280, 720, 1920, 1080), "the failure is remembered");
        metalfx::Release();
        Check(metalfx::FailedFor(1280, 720, 1920, 1080), "Release does not forget it");
        Check(!metalfx::FailedFor(1280, 720, 2560, 1440), "another size is not blocked");

        Check(encode(out, 3, 5) && Reaches(ev, 5, 5000), "the good size works again afterwards");
        metalfx::Release();
    }
    printf(g_bad ? "%d FAILED\n" : "all passed\n", g_bad);
    return g_bad ? 1 : 0;
}
