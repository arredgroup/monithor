#pragma once
#include <juce_core/juce_core.h>

// Returns the raw process arguments from NSProcessInfo (index 0 = executable path).
// Unlike JUCE's commandLine string, this correctly handles paths that contain spaces.
juce::StringArray mac_get_process_args();
