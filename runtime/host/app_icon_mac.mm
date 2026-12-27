// See app_icon.h.
#include "app_icon.h"

#include <cstdio>

#import <AppKit/AppKit.h>

namespace AppIcon
{
void SetOnce(const std::filesystem::path& png)
{
    @autoreleasepool
    {
        NSString* app = NSBundle.mainBundle.bundlePath;
        if (![app.pathExtension isEqualToString:@"app"])
            return;
        // The file that holds a custom icon. Its name ends in a carriage return.
        if ([NSFileManager.defaultManager
                fileExistsAtPath:[app stringByAppendingPathComponent:@"Icon\r"]])
            return;
        NSImage* image = [[NSImage alloc] initWithContentsOfFile:@(png.c_str())];
        // Fails when the app's folder is read-only, as when macOS runs a quarantined app from a
        // copy of its own. The generic icon stays, and the next start tries again.
        const BOOL ok = image && [NSWorkspace.sharedWorkspace setIcon:image forFile:app options:0];
        fprintf(stderr, "[icon] Finder icon of %s: %s\n", app.fileSystemRepresentation,
                ok ? "set to the game's" : "could not be set");
#if !__has_feature(objc_arc)
        [image release];
#endif
    }
}
} // namespace AppIcon
