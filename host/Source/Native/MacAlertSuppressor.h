#pragma once

// MacAlertSuppressor: automatically dismisses native NSAlert/NSPanel dialogs
// that appear during plugin scanning (e.g. iZotope "file not found" alerts).
// Only compiled on macOS; no-op pImpl on other platforms.

#include <memory>

class MacAlertSuppressor
{
public:
    MacAlertSuppressor();
    ~MacAlertSuppressor();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
