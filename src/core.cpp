#include "abyss/core.hpp"

#include <algorithm>
#include <limits>

namespace abyss
{

void AutoHideTimer::Reset(const std::uint64_t now) noexcept
{
    since_ = now;
}

bool AutoHideTimer::Ready(const HideTarget target, const std::uint64_t now,
                          const std::uint32_t delay_seconds) noexcept
{
    if (target != previous_)
    {
        previous_ = target;
        Reset(now);
    }
    return (target == HideTarget::arrow || target == HideTarget::text) &&
           now - since_ >= static_cast<std::uint64_t>(delay_seconds) * 1000ULL;
}

bool IsAllowedDelay(const std::uint32_t seconds) noexcept
{
    return std::find(kDelayOptionsSeconds.begin(), kDelayOptionsSeconds.end(), seconds) !=
           kDelayOptionsSeconds.end();
}

AppSettings NormalizeSettings(AppSettings settings) noexcept
{
    if (!IsAllowedDelay(settings.delay_seconds))
    {
        settings.delay_seconds = kDefaultDelaySeconds;
    }
    return settings;
}

ScreenPoint RaiseMenuAnchor(ScreenPoint point) noexcept
{
    point.y -= kMenuAnchorOffsetPixels;
    return point;
}

bool ParseUnsignedDecimal(const std::wstring_view text, std::uint32_t& value) noexcept
{
    if (text.empty())
    {
        return false;
    }

    std::uint64_t parsed = 0;
    for (const wchar_t character : text)
    {
        if (character < L'0' || character > L'9')
        {
            return false;
        }
        parsed = parsed * 10U + static_cast<std::uint64_t>(character - L'0');
        if (parsed > std::numeric_limits<std::uint32_t>::max())
        {
            return false;
        }
    }

    value = static_cast<std::uint32_t>(parsed);
    return true;
}

std::uint32_t ParseProcessId(const std::wstring_view text) noexcept
{
    std::uint32_t value = 0;
    return ParseUnsignedDecimal(text, value) ? value : 0;
}

std::wstring BuildStartupCommand(const std::wstring_view executable_path)
{
    if (executable_path.empty() || executable_path.find(L'"') != std::wstring_view::npos)
    {
        return {};
    }

    std::wstring command;
    command.reserve(executable_path.size() + 2);
    command.push_back(L'"');
    command.append(executable_path);
    command.push_back(L'"');
    return command;
}

std::wstring BuildWatchdogCommand(const std::wstring_view executable_path,
                                  const std::uint32_t process_id)
{
    std::wstring command = BuildStartupCommand(executable_path);
    if (command.empty() || process_id == 0)
    {
        return {};
    }

    command += L" --watch ";
    command += std::to_wstring(process_id);
    return command;
}

std::wstring BuildRestoreCommand(const std::wstring_view executable_path,
                                 const std::uint32_t roles)
{
    std::wstring command = BuildStartupCommand(executable_path);
    if (!command.empty())
    {
        command += L" --restore ";
        command += std::to_wstring(roles);
    }
    return command;
}

bool IsStartupApprovalDisabled(const std::uint8_t* const data, const std::size_t size) noexcept
{
    return data != nullptr && size > 0 && (data[0] & 0x01U) != 0;
}

} // namespace abyss
