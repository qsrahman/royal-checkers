#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>

#include "ai/ai.h"

namespace checkers {

// Runs searches one at a time on a single background thread. It knows nothing about the UI:
// finished searches are handed to a callback that runs on the worker thread, so the owner
// must forward the result to its own thread safely.
//
// Each request carries a token the owner picks (for example a game generation). The worker
// only echoes it back; deciding whether a result is still wanted is the owner's job, so a
// result that was cancelled too late to stop can still arrive and must be checked.
class AiWorker {
public:
    // Called on the worker thread, never while the worker's internal lock is held.
    using ResultCallback = std::function<void(std::uint64_t token, SearchResult result)>;

    explicit AiWorker(ResultCallback onResult);
    // Cancels any running search and waits for the thread, so the callback is never invoked
    // after the destructor returns.
    ~AiWorker();

    AiWorker(const AiWorker&) = delete;
    AiWorker& operator=(const AiWorker&) = delete;

    // Searches a copy of `snapshot`; `earlier` are the game's positions before it. Replaces any
    // earlier request, running or waiting; the replaced search is cancelled and reports nothing.
    void request(std::uint64_t token, const TurnState& snapshot, const DifficultySettings& settings,
                 EarlierPositions earlier = {});

    // Cancels the running or waiting search, which then reports nothing.
    void cancel();

private:
    struct Request {
        std::uint64_t token;
        TurnState snapshot;
        DifficultySettings settings;
        EarlierPositions earlier;
    };

    void run();

    ResultCallback onResult_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::optional<Request> pending_;  // guarded by mutex_
    bool stopping_ = false;           // guarded by mutex_
    // Written under mutex_, read without it by the running search.
    std::atomic<bool> cancel_{ false };
    // Declared last so the thread starts after everything it uses exists.
    std::thread thread_;
};

}  // namespace checkers
