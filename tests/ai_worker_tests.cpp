#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <future>
#include <limits>
#include <mutex>
#include <thread>
#include <vector>

#include "ai/ai_worker.h"

namespace checkers {
namespace {

using namespace std::chrono_literals;

// Long enough that only cancellation can end it: no depth limit that matters and no budget.
constexpr DifficultySettings kEndlessSearch{ Evaluation::Positional, 60,
                                             std::numeric_limits<long>::max() };

TurnState startPosition() {
    return TurnState{ Board::startingPosition(), Side::Black, 0 };
}

// Records every delivery and lets a test wait for the next one.
class Deliveries {
public:
    AiWorker::ResultCallback callback() {
        return [this](std::uint64_t token, SearchResult result) {
            const std::lock_guard<std::mutex> lock(mutex_);
            tokens_.push_back(token);
            results_.push_back(std::move(result));
            arrived_.notify_all();
        };
    }

    // Waits until `count` results have arrived; false if they did not within the timeout.
    bool waitFor(std::size_t count) {
        std::unique_lock<std::mutex> lock(mutex_);
        return arrived_.wait_for(lock, 30s, [&] { return tokens_.size() >= count; });
    }

    std::vector<std::uint64_t> tokens() {
        const std::lock_guard<std::mutex> lock(mutex_);
        return tokens_;
    }

    SearchResult result(std::size_t index) {
        const std::lock_guard<std::mutex> lock(mutex_);
        return results_.at(index);
    }

private:
    std::mutex mutex_;
    std::condition_variable arrived_;
    std::vector<std::uint64_t> tokens_;
    std::vector<SearchResult> results_;
};

TEST(SearchBestMoveCancelTest, AFlagSetBeforeTheSearchStopsItAtOnceWithoutAMove) {
    const std::atomic<bool> cancel{ true };
    const SearchResult result = searchBestMove(startPosition(), kEndlessSearch, &cancel);
    EXPECT_TRUE(result.cancelled);
    EXPECT_FALSE(result.bestMove.has_value());
    EXPECT_LE(result.nodes, 2);
}

TEST(SearchBestMoveCancelTest, AFlagSetFromAnotherThreadStopsARunningSearch) {
    std::atomic<bool> cancel{ false };
    std::thread canceller([&] {
        std::this_thread::sleep_for(50ms);
        cancel.store(true);
    });
    const SearchResult result = searchBestMove(startPosition(), kEndlessSearch, &cancel);
    canceller.join();

    EXPECT_TRUE(result.cancelled);
    EXPECT_FALSE(result.bestMove.has_value());
}

TEST(SearchBestMoveCancelTest, AnUnsetFlagChangesNothing) {
    const std::atomic<bool> cancel{ false };
    const TurnState position = startPosition();
    const SearchResult withFlag = searchBestMove(position, settingsFor(Difficulty::Easy), &cancel);
    const SearchResult without = searchBestMove(position, Difficulty::Easy);
    EXPECT_FALSE(withFlag.cancelled);
    ASSERT_TRUE(withFlag.bestMove.has_value());
    EXPECT_EQ(*withFlag.bestMove, *without.bestMove);
    EXPECT_EQ(withFlag.nodes, without.nodes);
}

TEST(AiWorkerTest, DeliversTheSameResultAsADirectSearchWithTheRequestsToken) {
    Deliveries deliveries;
    AiWorker worker(deliveries.callback());
    const TurnState position = startPosition();

    worker.request(7, position, settingsFor(Difficulty::Medium));
    ASSERT_TRUE(deliveries.waitFor(1));

    const SearchResult expected = searchBestMove(position, Difficulty::Medium);
    EXPECT_EQ(deliveries.tokens(), std::vector<std::uint64_t>{ 7 });
    const SearchResult actual = deliveries.result(0);
    ASSERT_TRUE(actual.bestMove.has_value());
    EXPECT_EQ(*actual.bestMove, *expected.bestMove);
    EXPECT_EQ(actual.score, expected.score);
}

TEST(AiWorkerTest, ServesSeveralRequestsInSequence) {
    Deliveries deliveries;
    AiWorker worker(deliveries.callback());

    worker.request(1, startPosition(), settingsFor(Difficulty::Easy));
    ASSERT_TRUE(deliveries.waitFor(1));
    worker.request(2, startPosition(), settingsFor(Difficulty::Easy));
    ASSERT_TRUE(deliveries.waitFor(2));

    EXPECT_EQ(deliveries.tokens(), (std::vector<std::uint64_t>{ 1, 2 }));
}

TEST(AiWorkerTest, CancelStopsARunningSearchAndNothingIsDelivered) {
    Deliveries deliveries;
    {
        AiWorker worker(deliveries.callback());
        worker.request(1, startPosition(), kEndlessSearch);
        std::this_thread::sleep_for(50ms);
        worker.cancel();

        // Proof that the worker is free again and the cancelled search left no result.
        worker.request(2, startPosition(), settingsFor(Difficulty::Easy));
        ASSERT_TRUE(deliveries.waitFor(1));
    }
    EXPECT_EQ(deliveries.tokens(), std::vector<std::uint64_t>{ 2 });
}

TEST(AiWorkerTest, ANewRequestReplacesARunningOne) {
    Deliveries deliveries;
    {
        AiWorker worker(deliveries.callback());
        worker.request(1, startPosition(), kEndlessSearch);
        std::this_thread::sleep_for(50ms);
        worker.request(2, startPosition(), settingsFor(Difficulty::Easy));
        ASSERT_TRUE(deliveries.waitFor(1));
    }
    EXPECT_EQ(deliveries.tokens(), std::vector<std::uint64_t>{ 2 });
}

TEST(AiWorkerTest, ANewRequestReplacesAWaitingOneWithoutRunningIt) {
    Deliveries deliveries;
    {
        AiWorker worker(deliveries.callback());
        // The first request is endless, so the second and third queue behind it; only the
        // last of those is ever searched.
        worker.request(1, startPosition(), kEndlessSearch);
        worker.request(2, startPosition(), kEndlessSearch);
        worker.request(3, startPosition(), settingsFor(Difficulty::Easy));
        ASSERT_TRUE(deliveries.waitFor(1));
    }
    EXPECT_EQ(deliveries.tokens(), std::vector<std::uint64_t>{ 3 });
}

TEST(AiWorkerTest, DestroyingTheWorkerCancelsARunningSearchAndJoins) {
    Deliveries deliveries;
    const auto started = std::chrono::steady_clock::now();
    {
        AiWorker worker(deliveries.callback());
        worker.request(1, startPosition(), kEndlessSearch);
        std::this_thread::sleep_for(50ms);
    }
    EXPECT_LT(std::chrono::steady_clock::now() - started, 10s);
    EXPECT_TRUE(deliveries.tokens().empty());
}

TEST(AiWorkerTest, DestroyingAnIdleWorkerAndCancellingWithoutARequestAreHarmless) {
    Deliveries deliveries;
    {
        AiWorker worker(deliveries.callback());
        worker.cancel();
    }
    { AiWorker idle(deliveries.callback()); }
    EXPECT_TRUE(deliveries.tokens().empty());
}

TEST(AiWorkerTest, ACancelBeforeARequestDoesNotCancelTheRequest) {
    Deliveries deliveries;
    AiWorker worker(deliveries.callback());
    worker.cancel();
    worker.request(5, startPosition(), settingsFor(Difficulty::Easy));
    ASSERT_TRUE(deliveries.waitFor(1));
    EXPECT_EQ(deliveries.tokens(), std::vector<std::uint64_t>{ 5 });
}

TEST(AiWorkerTest, ResultsOfAFinishedGameCarryNoMove) {
    Board board;
    board.setPiece(Square{ 2, 1 }, Piece{ Side::Black, PieceType::Man });

    Deliveries deliveries;
    AiWorker worker(deliveries.callback());
    worker.request(9, TurnState{ board, Side::Black, 0 }, settingsFor(Difficulty::Easy));
    ASSERT_TRUE(deliveries.waitFor(1));
    EXPECT_FALSE(deliveries.result(0).bestMove.has_value());
}

}  // namespace
}  // namespace checkers
