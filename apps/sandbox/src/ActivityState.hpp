#ifndef CB_SANDBOX_ACTIVITYSTATE_HPP
#define CB_SANDBOX_ACTIVITYSTATE_HPP

#include <atomic>

namespace cb::sandbox
{

// SDL may deliver application events from a different thread. A single
// atomic bitset makes background + retirement one indivisible transition.
class ActivityState final
{
public:
    void request_quit() noexcept
    {
        _flags.fetch_or(quit_flag);
    }

    void enter_background() noexcept
    {
        _flags.fetch_or(background_flag | retirement_flag);
    }

    void enter_foreground() noexcept
    {
        // A resume must not hide an unacknowledged retirement request.
        _flags.fetch_and(~background_flag);
    }

    // The renderer calls this only when it owns no surface generation.
    void acknowledge_retirement() noexcept
    {
        _flags.fetch_and(~retirement_flag);
    }

    [[nodiscard]] bool quit_requested() const noexcept
    {
        return (_flags.load() & quit_flag) != 0U;
    }

    [[nodiscard]] bool foreground() const noexcept
    {
        return (_flags.load() & background_flag) == 0U;
    }

    [[nodiscard]] bool retirement_requested() const noexcept
    {
        return (_flags.load() & (background_flag | retirement_flag)) != 0U;
    }

private:
    static constexpr unsigned quit_flag = 1U;
    static constexpr unsigned background_flag = 2U;
    static constexpr unsigned retirement_flag = 4U;

    std::atomic<unsigned> _flags { 0U };
};

} // namespace cb::sandbox

#endif // CB_SANDBOX_ACTIVITYSTATE_HPP
