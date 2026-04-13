#include "MacAlertSuppressor.h"

#import <Cocoa/Cocoa.h>
#import <dispatch/dispatch.h>

// ── ObjC observer ─────────────────────────────────────────────────────────────

@interface MACAlertObserver : NSObject
- (void)windowBecameKey:(NSNotification*)note;
@end

@implementation MACAlertObserver

- (void)windowBecameKey:(NSNotification*)note
{
    NSWindow* win = note.object;
    if (!win) return;

    // Only intercept floating panels / alerts, not the main app window.
    // NSPanel is the superclass of NSAlert's window.
    if (![win isKindOfClass:[NSPanel class]] && ![win isKindOfClass:[NSAlert class]])
    {
        // Also catch plain NSWindow used by some plugins (check title keywords)
        NSString* title = win.title ?: @"";
        BOOL looksLikeAlert = [title containsString:@"cannot be found"] ||
                              [title containsString:@"reinstall"]       ||
                              [title containsString:@"not found"]       ||
                              [title containsString:@"error"]           ||
                              [title containsString:@"Error"];
        if (!looksLikeAlert)
            return;
    }

    // Give AppKit a moment to finish showing the window before clicking.
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                   dispatch_get_main_queue(), ^{
        // If the app is in a modal run loop, break out of it.
        if ([NSApp modalWindow] == win)
        {
            [NSApp stopModalWithCode:NSModalResponseOK];
            return;
        }

        // Otherwise, click the default button (first button = OK/Continue/etc.)
        if ([win isKindOfClass:[NSPanel class]] || win.isVisible)
        {
            NSView* contentView = win.contentView;
            // Walk subviews looking for a button to click
            NSButton* defaultBtn = nil;
            NSMutableArray* queue = [NSMutableArray arrayWithObject:contentView];
            while (queue.count > 0)
            {
                NSView* v = queue.firstObject;
                [queue removeObjectAtIndex:0];
                if ([v isKindOfClass:[NSButton class]])
                {
                    NSButton* btn = (NSButton*)v;
                    // Prefer the default button; fall back to the first one found
                    if (btn.keyEquivalent != nil &&
                        [btn.keyEquivalent isEqualToString:@"\r"])
                    {
                        defaultBtn = btn;
                        break;
                    }
                    if (!defaultBtn)
                        defaultBtn = btn;
                }
                [queue addObjectsFromArray:v.subviews];
            }

            if (defaultBtn)
                [defaultBtn performClick:nil];
            else
                [win close];
        }
    });
}

@end

// ── MacAlertSuppressor pImpl ──────────────────────────────────────────────────

struct MacAlertSuppressor::Impl
{
    MACAlertObserver* observer = nil;

    Impl()
    {
        observer = [[MACAlertObserver alloc] init];

        [[NSNotificationCenter defaultCenter]
            addObserver:observer
               selector:@selector(windowBecameKey:)
                   name:NSWindowDidBecomeKeyNotification
                 object:nil];
    }

    ~Impl()
    {
        [[NSNotificationCenter defaultCenter] removeObserver:observer];
        observer = nil;
    }
};

MacAlertSuppressor::MacAlertSuppressor()
    : impl(std::make_unique<Impl>()) {}

MacAlertSuppressor::~MacAlertSuppressor() = default;
