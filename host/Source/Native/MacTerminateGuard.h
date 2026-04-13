#pragma once
#include <functional>
#include <string>

// Runs fn() with a custom std::terminate() handler installed.
// If the plugin's GetPluginFactory() causes std::terminate() to be called
// (via uncaught exception hitting a noexcept boundary, or explicit call),
// this guard catches it and returns false with outError set.
//
// IMPORTANT: Must only be called from the main thread.
// After recovery, fn()'s stack is abandoned without destructors — safe
// only for scan-and-skip use cases where the crashed plugin is discarded.
//
// Returns true  → fn() completed normally.
// Returns false → std::terminate() was intercepted; outError describes why.
bool mac_terminate_guard_call(const std::function<void()>& fn, std::string& outError);
