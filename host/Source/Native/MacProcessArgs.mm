#include "MacProcessArgs.h"
#import <Foundation/Foundation.h>

juce::StringArray mac_get_process_args()
{
    juce::StringArray result;
    for (NSString* arg in [[NSProcessInfo processInfo] arguments])
        result.add(juce::String::fromUTF8([arg UTF8String]));
    return result;
}
