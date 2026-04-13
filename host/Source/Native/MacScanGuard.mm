#include "MacScanGuard.h"
#import <Foundation/Foundation.h>

bool mac_scan_guard_call(const std::function<void()>& fn, std::string& outError)
{
    @try
    {
        fn();
        return true;
    }
    @catch (NSException* e)
    {
        // NSExceptions from plugins (e.g. iZotope calling NSAlert on init)
        // arrive here instead of triggering std::terminate().
        NSString* desc = [NSString stringWithFormat:@"%@: %@",
                          e.name ?: @"NSException", e.reason ?: @"(sin razon)"];
        outError = std::string(desc.UTF8String ?: "(error desconocido)");
        return false;
    }
    @catch (...)
    {
        outError = "Excepcion nativa desconocida durante scan de plugin";
        return false;
    }
}
