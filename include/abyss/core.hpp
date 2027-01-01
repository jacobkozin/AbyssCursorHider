#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace abyss
{

inline constexpr std::uint32_t kDefaultDelaySeconds = 3;
inline constexpr int kMenuAnchorOffsetPixels = 8;
inline constexpr std::array<std::uint32_t, 8> kDelayOptionsSeconds = {
    1, 2, 3, 5, 10, 15, 30, 60,
};

struct AppSettings
{
    bool enabled = true;
    std::uint32_t delay_seconds = kDefaultDelaySeconds;
};

struct ScreenPoint
{
    int x = 0;
    int y = 0;
};

enum class HideTarget
{
    none,
    arrow,
    text,
    all, // Explicit Hide Now only.
};

// An automatic hide is valid only while the same eligible shape stays idle.
class AutoHideTimer final
{
  public:
    void Reset(std::uint64_t now) noexcept;
    [[nodiscard]] bool Ready(HideTarget target, std::uint64_t now,
                             std::uint32_t delay_seconds) noexcept;

  private:
    HideTarget previous_ = HideTarget::none;
    std::uint64_t since_ = 0;
};

[[nodiscard]] bool IsAllowedDelay(std::uint32_t seconds) noexcept;
[[nodiscard]] AppSettings NormalizeSettings(AppSettings settings) noexcept;
[[nodiscard]] ScreenPoint RaiseMenuAnchor(ScreenPoint point) noexcept;

// Parses a plain decimal number: digits only, no sign or spaces, and no larger
// than 4294967295. Returns false and leaves `value` alone otherwise.
[[nodiscard]] bool ParseUnsignedDecimal(std::wstring_view text, std::uint32_t& value) noexcept;

// Like ParseUnsignedDecimal, but returns 0 for anything invalid, including 0.
[[nodiscard]] std::uint32_t ParseProcessId(std::wstring_view text) noexcept;

// Returns an empty string when the path cannot be represented safely as a
// Windows Run-key command.
[[nodiscard]] std::wstring BuildStartupCommand(std::wstring_view executable_path);

// Builds the command line that starts this executable as the cursor watchdog
// for the given process: "<path>" --watch <process-id>. Returns an empty string
// for an unsafe path or a zero process ID.
[[nodiscard]] std::wstring BuildWatchdogCommand(std::wstring_view executable_path,
                                                std::uint32_t process_id);

// Builds the command line that starts this executable to reload the cursor
// scheme once, check that the given cursor roles are visible again and exit:
// "<path>" --restore <roles>. Returns an empty string for an unsafe path.
[[nodiscard]] std::wstring BuildRestoreCommand(std::wstring_view executable_path,
                                               std::uint32_t roles);

// Task Manager's Startup apps page stores its on/off switch as a REG_BINARY
// value whose first byte is odd when the user turned the entry off.
[[nodiscard]] bool IsStartupApprovalDisabled(const std::uint8_t* data, std::size_t size) noexcept;

} // namespace abyss
