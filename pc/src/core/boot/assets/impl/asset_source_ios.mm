#include "cr/boot/assets/impl/asset_source_ios.hpp"

#import <UIKit/UIKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include "cr/boot/assets/setup.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/utility/log.hpp"

#include <string>

CR_FILENAME_LOGGER();

@interface CRIsoPickerDelegate : NSObject <UIDocumentPickerDelegate>
@property (nonatomic) BOOL done;
@property (nonatomic) BOOL cancelled;
@property (nonatomic, strong) NSURL *url;
@end

@implementation CRIsoPickerDelegate
- (void)documentPicker:(UIDocumentPickerViewController *)controller didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls {
    if (urls.count > 0) self.url = urls.firstObject;
    else self.cancelled = YES;
    self.done = YES;
}
- (void)documentPickerWasCancelled:(UIDocumentPickerViewController *)controller {
    self.cancelled = YES;
    self.done = YES;
}
@end

namespace {

UIViewController* topViewController() {
    UIWindow *win = nil;
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:[UIWindowScene class]]) continue;
        UIWindowScene *ws = (UIWindowScene *)scene;
        for (UIWindow *w in ws.windows) {
            if (w.isKeyWindow) { win = w; break; }
        }
        if (!win && ws.windows.count > 0) win = ws.windows.firstObject;
        if (win) break;
    }
    UIViewController *vc = win.rootViewController;
    while (vc.presentedViewController) vc = vc.presentedViewController;
    return vc;
}

NSURL* presentIsoPicker() {
    NSArray<NSString *> *exts = @[@"iso", @"gcm", @"ciso", @"gcz", @"wia", @"rvz", @"wbfs"];
    NSMutableArray<UTType *> *types = [NSMutableArray array];
    for (NSString *ext in exts) {
        UTType *t = [UTType typeWithFilenameExtension:ext];
        if (t) [types addObject:t];
    }
    if (types.count == 0) [types addObject:[UTType typeWithIdentifier:@"public.data"]];

    CRIsoPickerDelegate *d = [[CRIsoPickerDelegate alloc] init];
    UIDocumentPickerViewController *picker =
        [[UIDocumentPickerViewController alloc] initForOpeningContentTypes:types];
    picker.delegate = d;
    picker.allowsMultipleSelection = NO;

    UIViewController *root = topViewController();
    if (!root) return nil;
    [root presentViewController:picker animated:YES completion:nil];

    while (!d.done) {
        [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode
                                 beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
    }
    return d.cancelled ? nil : d.url;
}

}

namespace cr::boot::assets::impl {

    AssetSourceIOS::AssetSourceIOS(cr::platform::IPlatform& platform)
        : mPlatform(platform) {}

    AssetSourceIOS::~AssetSourceIOS() {
        ReleaseScopedAccess();
    }

    void AssetSourceIOS::ReleaseScopedAccess() {
        if (!mScopedUrl) {
            return;
        }
        NSURL* url = (__bridge_transfer NSURL*)mScopedUrl;
        mScopedUrl = nullptr;
        [url stopAccessingSecurityScopedResource];
    }

    bool AssetSourceIOS::EnsureDataDirectory() {
        Config::paths.data_path.value = Paths::GetWriteDir();
        Paths::EnsureDirectory(Paths::GetUserDir());
        Config::WriteConfig();
        return true;
    }

    bool AssetSourceIOS::AcquireDiscImage(std::string& outPath) {
        if (!mPlatform.InitVideo()) {
            return false;
        }

        mPlatform.ShowSimpleMessageBox(
            cr::platform::IPlatform::MessageBoxFlags::MSG_INFORMATION,
            GAME_TITLE,
            "Game assets not found.\n\n"
            "Please select your Twilight Princess GameCube disc file.",
            nullptr);

        while (true) {
            std::string selected;
            @autoreleasepool {
                NSURL* url = presentIsoPicker();
                if (!url) {
                    LOG_INFO("User cancelled file selection.");
                    return false;
                }

                ReleaseScopedAccess();
                if ([url startAccessingSecurityScopedResource]) {
                    mScopedUrl = (__bridge_retained void*)url;
                }

                const char* path = url.path.UTF8String;
                selected = path ? path : "";
            }

            if (!selected.empty() && cr::boot::assets::IsValidDiscImage(selected.c_str())) {
                LOG_INFO("Selected ISO: {}", selected);
                outPath = selected;
                return true;
            }

            ReleaseScopedAccess();
            mPlatform.ShowSimpleMessageBox(
                cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
                "Invalid ISO",
                "Not a recognized Twilight Princess disc image.\n"
                "Wii discs are not supported yet.\n"
                "Supported formats: ISO, GCM, CISO, GCZ, WIA, RVZ, WBFS\n\n"
                "Please select the correct file.",
                nullptr);
        }
    }
}
