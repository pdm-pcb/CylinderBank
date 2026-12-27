#ifndef CB_SANDBOX_SURFACEGATE_HPP
#define CB_SANDBOX_SURFACEGATE_HPP

#include <condition_variable>
#include <mutex>

namespace cb::sandbox
{

class SurfaceGate
{
  public:
    void open()
    {
        std::lock_guard const lock { _mutex };
        _ready = true;
    }

    void close_and_wait()
    {
        std::unique_lock lock { _mutex };

        _ready = false;

        _released.wait(lock, [this] { return !_leased; });
    }

    [[nodiscard]] bool ready() const
    {
        std::lock_guard const lock { _mutex };

        return _ready;
    }

    [[nodiscard]] bool try_acquire()
    {
        std::lock_guard const lock { _mutex };

        if(!_ready || _leased)
        {
            return false;
        }

        _leased = true;

        return true;
    }

    void release()
    {
        {
            std::lock_guard const lock { _mutex };

            _leased = false;
        }

        _released.notify_all();
    }

  private:
    mutable std::mutex _mutex;
    std::condition_variable _released;

    bool _ready { false };
    bool _leased { false };
};

class SurfaceLease
{
  public:
    explicit SurfaceLease(SurfaceGate &gate)
        : _gate { gate.try_acquire() ? &gate : nullptr }
    {
    }

    ~SurfaceLease()
    {
        if(_gate)
        {
            _gate->release();
        }
    }

    SurfaceLease(SurfaceLease const &) = delete;
    SurfaceLease &operator=(SurfaceLease const &) = delete;

    [[nodiscard]] explicit operator bool() const noexcept
    {
        return _gate != nullptr;
    }

  private:
    SurfaceGate *_gate;
};

} // namespace cb::sandbox

#endif // CB_SANDBOX_SURFACEGATE_HPP