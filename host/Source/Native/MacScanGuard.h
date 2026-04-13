#pragma once
#include <functional>
#include <string>

// Wraps a scan call in @try/@catch to intercept NSExceptions thrown by
// misbehaving plugins during GetPluginFactory() / findAllTypesForFile().
// Without this, an NSException from a plugin propagates through C++ code
// and triggers std::terminate() before any C++ catch can handle it.
//
// Returns true  → fn() completed normally.
// Returns false → an NSException (or other native exception) was caught;
//                 outError contains the exception description.
bool mac_scan_guard_call(const std::function<void()>& fn, std::string& outError);
