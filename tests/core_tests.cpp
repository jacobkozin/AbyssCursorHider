#include "abyss/core.hpp"

#include <iostream>
#include <string_view>

namespace
{

int g_failures = 0;

void Check(const bool condition, const std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        ++g_failures;
    }
}

void CheckAutoHide(const std::uint32_t delay)
{
    using abyss::HideTarget;
    abyss::AutoHideTimer timer;
    const std::uint64_t ms = 1000ULL * delay;
    const std::uint64_t start = 5000000000ULL;
    Check(!timer.Ready(HideTarget::arrow, start, delay), "start with a full delay");
    Check(!timer.Ready(HideTarget::arrow, start + ms - 1, delay), "do not hide early");
    Check(timer.Ready(HideTarget::arrow, start + ms, delay), "an idle arrow can hide");
    Check(timer.Ready(HideTarget::arrow, start + ms + 100, delay), "stay hidden while idle");

    const auto hover = start + 2 * ms;
    Check(!timer.Ready(HideTarget::none, hover, delay), "restore on stationary hover change");
    Check(!timer.Ready(HideTarget::none, hover + 5 * ms, delay), "keep feedback visible");
    const auto back = hover + 6 * ms;
    Check(!timer.Ready(HideTarget::arrow, back, delay), "restart on return to the arrow");
    Check(!timer.Ready(HideTarget::arrow, back + ms - 1, delay), "wait the full delay again");
    Check(!timer.Ready(HideTarget::text, back + ms, delay), "restart on arrow to text");
    Check(timer.Ready(HideTarget::text, back + 2 * ms, delay), "an idle text cursor can hide");
    timer.Reset(back + 3 * ms);
    Check(!timer.Ready(HideTarget::text, back + 4 * ms - 1, delay), "input resets the timer");
    Check(timer.Ready(HideTarget::text, back + 4 * ms, delay), "hide after renewed inactivity");
    Check(!timer.Ready(HideTarget::all, back + 5 * ms, delay), "never auto-hide all roles");
    Check(!timer.Ready(HideTarget::all, back + 6 * ms, delay), "manual hide stays explicit");
}

} // namespace

int main()
{
    using abyss::AppSettings;

    for (const std::uint32_t delay : abyss::kDelayOptionsSeconds)
    {
        Check(abyss::IsAllowedDelay(delay), "documented delay should be accepted");
        CheckAutoHide(delay);
    }
    Check(!abyss::IsAllowedDelay(0), "zero delay should be rejected");
    Check(!abyss::IsAllowedDelay(4), "undocumented delay should be rejected");
    Check(!abyss::IsAllowedDelay(3600), "oversized delay should be rejected");

    const AppSettings normalized = abyss::NormalizeSettings({false, 999});
    Check(!normalized.enabled, "normalization should preserve the enabled state");
    Check(normalized.delay_seconds == abyss::kDefaultDelaySeconds,
          "invalid delay should fall back to the default");

    Check(abyss::BuildStartupCommand(L"C:\\Program Files\\Abyss\\AbyssCursorHide.exe") ==
              L"\"C:\\Program Files\\Abyss\\AbyssCursorHide.exe\"",
          "startup command should quote the executable path");
    Check(abyss::BuildStartupCommand(L"").empty(), "empty executable path should be rejected");
    Check(abyss::BuildStartupCommand(L"C:\\bad\"path.exe").empty(),
          "embedded quote should be rejected");

    Check(abyss::ParseProcessId(L"12345") == 12345U, "valid process ID should be accepted");
    Check(abyss::ParseProcessId(L"") == 0U, "empty process ID should be rejected");
    Check(abyss::ParseProcessId(L"0") == 0U, "zero process ID should be rejected");
    Check(abyss::ParseProcessId(L"12x") == 0U, "non-numeric process ID should be rejected");
    Check(abyss::ParseProcessId(L"4294967296") == 0U,
          "process ID larger than a DWORD should be rejected");

    Check(abyss::BuildWatchdogCommand(L"C:\\Program Files\\Abyss\\AbyssCursorHide.exe", 4321) ==
              L"\"C:\\Program Files\\Abyss\\AbyssCursorHide.exe\" --watch 4321",
          "watchdog command should quote the path and pass the process ID");
    Check(abyss::BuildWatchdogCommand(L"C:\\Abyss\\AbyssCursorHide.exe", 0).empty(),
          "watchdog command should reject a zero process ID");
    Check(abyss::BuildWatchdogCommand(L"C:\\bad\"path.exe", 4321).empty(),
          "watchdog command should reject an unsafe path");
    Check(abyss::ParseProcessId(L"4321") == 4321U,
          "watchdog process ID should round-trip through the parser");

    std::uint32_t parsed = 7;
    Check(abyss::ParseUnsignedDecimal(L"0", parsed) && parsed == 0U, "zero should parse as a number");
    Check(abyss::ParseUnsignedDecimal(L"65535", parsed) && parsed == 65535U,
          "a role mask should parse");
    Check(abyss::ParseUnsignedDecimal(L"4294967295", parsed) && parsed == 4294967295U,
          "the largest 32-bit value should parse");
    parsed = 7;
    Check(!abyss::ParseUnsignedDecimal(L"4294967296", parsed) && parsed == 7U,
          "a value above 32 bits should be rejected and leave the output alone");
    Check(!abyss::ParseUnsignedDecimal(L"", parsed), "an empty number should be rejected");
    Check(!abyss::ParseUnsignedDecimal(L"-1", parsed), "a sign should be rejected");
    Check(!abyss::ParseUnsignedDecimal(L" 1", parsed), "a space should be rejected");
    Check(!abyss::ParseUnsignedDecimal(L"0x10", parsed), "hexadecimal should be rejected");

    Check(abyss::BuildRestoreCommand(L"C:\\Program Files\\Abyss\\AbyssCursorHide.exe", 65535) ==
              L"\"C:\\Program Files\\Abyss\\AbyssCursorHide.exe\" --restore 65535",
          "restore command should quote the path and pass the roles to check");
    Check(abyss::BuildRestoreCommand(L"", 65535).empty(),
          "restore command should reject an empty path");
    Check(abyss::BuildRestoreCommand(L"C:\\bad\"path.exe", 65535).empty(),
          "restore command should reject an unsafe path");

    const std::uint8_t enabled_by_default[] = {0x02, 0x00, 0x00, 0x00};
    const std::uint8_t disabled_in_task_manager[] = {0x03, 0x00, 0x00, 0x00};
    const std::uint8_t enabled_alternate[] = {0x06, 0x00, 0x00, 0x00};
    const std::uint8_t disabled_alternate[] = {0x07, 0x00, 0x00, 0x00};
    Check(!abyss::IsStartupApprovalDisabled(enabled_by_default, sizeof(enabled_by_default)),
          "an even StartupApproved flag should mean enabled");
    Check(abyss::IsStartupApprovalDisabled(disabled_in_task_manager,
                                           sizeof(disabled_in_task_manager)),
          "an odd StartupApproved flag should mean disabled");
    Check(!abyss::IsStartupApprovalDisabled(enabled_alternate, sizeof(enabled_alternate)),
          "flag 0x06 should mean enabled");
    Check(abyss::IsStartupApprovalDisabled(disabled_alternate, sizeof(disabled_alternate)),
          "flag 0x07 should mean disabled");
    Check(!abyss::IsStartupApprovalDisabled(nullptr, 0),
          "a missing StartupApproved value should not block startup");

    const abyss::ScreenPoint anchor = abyss::RaiseMenuAnchor({120, 900});
    Check(anchor.x == 120, "menu anchor adjustment should preserve x");
    Check(anchor.y == 892, "menu anchor should move exactly eight pixels upward");
    const abyss::ScreenPoint negative_anchor = abyss::RaiseMenuAnchor({-100, -50});
    Check(negative_anchor.x == -100 && negative_anchor.y == -58,
          "menu anchor should preserve negative multi-monitor coordinates");

    if (g_failures == 0)
    {
        std::cout << "All core tests passed.\n";
    }
    return g_failures == 0 ? 0 : 1;
}
