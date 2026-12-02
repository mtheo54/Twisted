// Fenêtres d'ouverture et d'enregistrement sous macOS (NSOpenPanel, NSSavePanel). Compilé avec ARC.
#include "Dialogs.h"

#import <Cocoa/Cocoa.h>

namespace skinstudio {

std::string openFileDialog(void*, Kind kind) {
    @autoreleasepool {
        NSOpenPanel* p = [NSOpenPanel openPanel];
        p.canChooseFiles = YES;
        p.canChooseDirectories = NO;
        p.allowsMultipleSelection = NO;
        p.message = kind == Kind::Skin ? @"Ouvrir un skin RAW 2" : @"Choisir une image ou une vidéo de fond";
        NSArray<NSString*>* exts = kind == Kind::Skin ? @[ @"raw2skin", @"zip" ]
                                                      : @[ @"png", @"jpg", @"jpeg", @"gif", @"bmp", @"webp", @"tif", @"tiff", @"heic", @"mp4", @"mov", @"m4v" ];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        p.allowedFileTypes = exts;  // macOS 10.15 compris (allowedContentTypes : 11 et plus)
#pragma clang diagnostic pop
        if ([p runModal] != NSModalResponseOK || p.URLs.count == 0) return {};
        return std::string(p.URLs.firstObject.path.UTF8String);
    }
}

std::string saveFileDialog(void*, const std::string& suggestedName) {
    @autoreleasepool {
        NSSavePanel* p = [NSSavePanel savePanel];
        p.nameFieldStringValue = [NSString stringWithUTF8String:suggestedName.c_str()];
        p.message = @"Enregistrer le skin";
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        p.allowedFileTypes = @[ @"raw2skin" ];
#pragma clang diagnostic pop
        if ([p runModal] != NSModalResponseOK || !p.URL) return {};
        return std::string(p.URL.path.UTF8String);
    }
}

} // namespace skinstudio
