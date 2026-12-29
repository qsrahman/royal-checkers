#include "ai/ai_worker.h"

#include <utility>

namespace checkers {

AiWorker::AiWorker(ResultCallback onResult)
    : onResult_(std::move(onResult)), thread_([this] { run(); }) {}

AiWorker::~AiWorker() {
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        pending_.reset();
        cancel_.store(true);
    }
    wake_.notify_one();
    thread_.join();
}

void AiWorker::request(std::uint64_t token, const TurnState& snapshot,
                       const DifficultySettings& settings, EarlierPositions earlier) {
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        pending_ = Request{ token, snapshot, settings, std::move(earlier) };
        // Stops whatever is running. The worker clears the flag when it takes this request.
        cancel_.store(true);
    }
    wake_.notify_one();
}

void AiWorker::cancel() {
    const std::lock_guard<std::mutex> lock(mutex_);
    pending_.reset();
    cancel_.store(true);
}

void AiWorker::run() {
    for (;;) {
        std::optional<Request> request;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [this] { return stopping_ || pending_.has_value(); });
            if (stopping_) {
                return;
            }
            request = std::move(pending_);
            pending_.reset();
            // Under the lock, so a cancel() or request() that comes after this point is seen
            // by the search and one that came before it is not mistaken for a new one.
            cancel_.store(false);
        }

        SearchResult result =
            searchBestMove(request->snapshot, request->settings, &cancel_, request->earlier);
        if (!result.cancelled) {
            onResult_(request->token, std::move(result));
        }
    }
}

}  // namespace checkers
