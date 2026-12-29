#include "ai/ai.h"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdlib>
#include <limits>
#include <vector>

namespace checkers {

namespace {

// Weights for Evaluation::Positional, in the same units as a man's value (100). They are small
// enough that material usually decides, and positional terms break ties between similar moves.
constexpr int kAdvancementPerRow = 2;  // per row a man has advanced from its back rank
constexpr int kNearCrowning = 15;      // extra for a man one step from the king row
constexpr int kCenterBonus = 4;        // per piece on the central 4x4 squares
constexpr int kMobilityPerMove = 6;    // per legal turn more than the opponent has

// A value above any reachable score, used as an open alpha-beta bound.
constexpr int kInfinity = kWinScore + 1;

// How many turns past the nominal depth a line may run while the side to move must capture.
// Forced captures are few, so this is cheap, and it bounds long capture chains.
constexpr int kMaxCaptureExtension = 4;

bool isCenterSquare(Square square) noexcept {
    return square.row >= 2 && square.row <= 5 && square.col >= 2 && square.col <= 5;
}

Side otherSide(Side side) noexcept {
    return side == Side::Red ? Side::Black : Side::Red;
}

// Score of a finished game for the side to move. A win scores higher the sooner it comes.
int finishedScore(const TurnState& state, GameStatus status, int ply) {
    if (status == GameStatus::Draw) {
        return 0;
    }
    // statusOf names the winner. It is normally the opponent of the side to move (the side to
    // move is stuck), but it is the side to move when the opponent has no pieces left.
    const bool sideToMoveWins = (status == GameStatus::RedWins) == (state.sideToMove == Side::Red);
    return sideToMoveWins ? kWinScore - ply : -(kWinScore - ply);
}

int mobility(const Board& board, Side side) {
    return static_cast<int>(generateLegalMoves(board, side).size());
}

// Material plus the per-piece terms of Evaluation::Positional: everything except mobility.
int evaluatePieces(const Board& board, Side perspective) {
    int score = 0;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square square{ row, col };
            const auto piece = board.pieceAt(square);
            if (!piece.has_value()) {
                continue;
            }

            int value = piece->type == PieceType::King ? kKingValue : kManValue;
            value += isCenterSquare(square) ? kCenterBonus : 0;
            if (piece->type == PieceType::Man) {
                const int advanced = piece->side == Side::Black ? row : kBoardSize - 1 - row;
                value += advanced * kAdvancementPerRow;
                if (advanced == kBoardSize - 2) {
                    value += kNearCrowning;
                }
            }
            score += piece->side == perspective ? value : -value;
        }
    }
    return score;
}

// The score of an ongoing position at the horizon, for the side to move. `legal` is that
// side's turns, so the search does not generate them a second time for the mobility term.
int evaluateLeaf(const TurnState& state, const std::vector<Move>& legal, Evaluation evaluation) {
    if (evaluation == Evaluation::Material) {
        return evaluateMaterial(state.board, state.sideToMove);
    }
    const int ownMobility = static_cast<int>(legal.size());
    return evaluatePieces(state.board, state.sideToMove) +
           kMobilityPerMove * (ownMobility - mobility(state.board, otherSide(state.sideToMove)));
}

// Counts visited positions and stops a search once `limit` is reached. A search that stops
// returns meaningless scores, so its caller must discard everything it produced.
struct Budget {
    long limit = std::numeric_limits<long>::max();
    long nodes = 0;
    // Set from another thread to stop the search; checked at every position.
    const std::atomic<bool>* cancel = nullptr;
    bool exhausted = false;
    bool cancelled = false;

    // Counts one more position; false once the budget is spent or the search is cancelled.
    bool spend() {
        if (cancel != nullptr && cancel->load(std::memory_order_relaxed)) {
            exhausted = true;
            cancelled = true;
            return false;
        }
        if (nodes >= limit) {
            exhausted = true;
            return false;
        }
        ++nodes;
        return true;
    }
};

// Everything a search carries besides the position being searched.
struct Search {
    Evaluation evaluation;
    Budget budget;
    // The positions leading to the one being searched: the game's earlier positions, then the
    // root, then the line searched so far. Used to recognize a third occurrence.
    std::vector<PositionKey> trail;

    Search(Evaluation evaluationToUse, const TurnState& root, const EarlierPositions& earlier)
        : evaluation(evaluationToUse), trail(earlier) {
        trail.push_back(PositionKey{ root.board, root.sideToMove });
    }
};

// Puts a position on the trail while its children are searched.
class TrailScope {
public:
    TrailScope(Search& search, const TurnState& state) : trail_(search.trail) {
        trail_.push_back(PositionKey{ state.board, state.sideToMove });
    }
    ~TrailScope() { trail_.pop_back(); }
    TrailScope(const TrailScope&) = delete;
    TrailScope& operator=(const TrailScope&) = delete;

private:
    std::vector<PositionKey>& trail_;
};

// How often `state`'s position occurred earlier on the trail. Only the plies since the last
// capture or promotion can match, and noProgressPlies counts exactly those.
int earlierOccurrences(const std::vector<PositionKey>& trail, const TurnState& state) {
    const std::size_t window =
        std::min(trail.size(), static_cast<std::size_t>(state.noProgressPlies));
    int occurrences = 0;
    for (std::size_t i = trail.size() - window; i < trail.size(); ++i) {
        if (trail[i].sideToMove == state.sideToMove && trail[i].board == state.board) {
            ++occurrences;
        }
    }
    return occurrences;
}

// The score of a position that needs no further search, if it is one: a finished game, a
// third occurrence, or the horizon. `legal` is the side to move's turns when ongoing.
std::optional<int> immediateScore(const TurnState& state, GameStatus status,
                                  const std::vector<Move>& legal, int depth, int ply,
                                  const Search& search) {
    if (status != GameStatus::Ongoing) {
        return finishedScore(state, status, ply);
    }
    // Wins come first, as in Game: only an ongoing position can be drawn by repetition.
    if (earlierOccurrences(search.trail, state) >= 2) {
        return 0;
    }
    // Legal turns are all captures or none are. At the horizon a pending capture is not a
    // quiet position (the side to move has no choice but to take), so keep searching.
    const bool mustCapture = !legal.front().captured.empty();
    if (depth <= 0 && (!mustCapture || depth <= -kMaxCaptureExtension)) {
        return evaluateLeaf(state, legal, search.evaluation);
    }
    return std::nullopt;
}

// Captures first (longer chains first), then crowning moves, so that good moves are searched
// early and prune more. The sort is stable: equal moves keep their generated order.
int orderingScore(const Move& move) {
    return 100 * static_cast<int>(move.captured.size()) + (move.promoted ? 50 : 0);
}

void orderMoves(std::vector<Move>& moves) {
    // Most positions are quiet, where every turn scores alike and a stable sort changes
    // nothing but still allocates; skip it.
    const auto isQuiet = [](const Move& move) {
        return orderingScore(move) == 0;
    };
    if (std::all_of(moves.begin(), moves.end(), isQuiet)) {
        return;
    }
    std::stable_sort(moves.begin(), moves.end(), [](const Move& lhs, const Move& rhs) {
        return orderingScore(lhs) > orderingScore(rhs);
    });
}

// Score of `state` for its side to move, searching `depth` more turns. `ply` is the distance
// from the root and only shapes the scores of decided games. Never prunes and never stops.
int negamax(const TurnState& state, int depth, int ply, Search& search) {
    search.budget.spend();

    std::vector<Move> legal;
    const GameStatus status = statusOf(state, legal);
    if (const auto score = immediateScore(state, status, legal, depth, ply, search)) {
        return *score;
    }

    const TrailScope scope(search, state);
    int best = -kInfinity;
    for (const Move& move : legal) {
        best = std::max(best, -negamax(applyTurn(state, move), depth - 1, ply + 1, search));
    }
    return best;
}

// Fail-soft alpha-beta: the result is exact when it lies inside (alpha, beta) and otherwise
// only a bound on the true score, which is all the caller needs. Returns 0 (to be discarded)
// once the budget is exhausted.
int alphaBeta(const TurnState& state, int depth, int ply, int alpha, int beta, Search& search) {
    if (!search.budget.spend()) {
        return 0;
    }

    std::vector<Move> legal;
    const GameStatus status = statusOf(state, legal);
    if (const auto score = immediateScore(state, status, legal, depth, ply, search)) {
        return *score;
    }

    const TrailScope scope(search, state);
    orderMoves(legal);
    int best = -kInfinity;
    for (const Move& move : legal) {
        const int score =
            -alphaBeta(applyTurn(state, move), depth - 1, ply + 1, -beta, -alpha, search);
        if (search.budget.exhausted) {
            return 0;
        }
        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) {
            break;
        }
    }
    return best;
}

// Searches `root` (which must be ongoing, with `legal` its turns, and already be the last
// entry of the trail) to a fixed depth. `first`, when given, is searched before the other
// turns: after a shallower iteration it is usually best, and a good first move prunes the
// rest. The result has no best move if the search was stopped.
SearchResult searchRoot(const TurnState& root, std::vector<Move> legal, int depth, Search& search,
                        const std::optional<Move>& first) {
    orderMoves(legal);
    if (first.has_value()) {
        const auto it = std::find(legal.begin(), legal.end(), *first);
        if (it != legal.end()) {
            std::rotate(legal.begin(), it, it + 1);
        }
    }

    SearchResult result;
    result.score = -kInfinity;
    for (const Move& move : legal) {
        // Only a move that beats the best so far matters, so search the rest with that bound.
        const int score =
            -alphaBeta(applyTurn(root, move), depth - 1, 1, -kInfinity, -result.score, search);
        if (search.budget.exhausted) {
            result.bestMove.reset();
            return result;
        }
        if (score > result.score) {
            result.score = score;
            result.bestMove = move;
        }
    }
    result.depth = depth;
    return result;
}

}  // namespace

int evaluateMaterial(const Board& board, Side perspective) {
    int score = 0;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const auto piece = board.pieceAt(Square{ row, col });
            if (!piece.has_value()) {
                continue;
            }
            const int value = piece->type == PieceType::King ? kKingValue : kManValue;
            score += piece->side == perspective ? value : -value;
        }
    }
    return score;
}

int evaluatePositional(const Board& board, Side perspective) {
    return evaluatePieces(board, perspective) +
           kMobilityPerMove *
               (mobility(board, perspective) - mobility(board, otherSide(perspective)));
}

int evaluate(const Board& board, Side perspective, Evaluation evaluation) {
    return evaluation == Evaluation::Positional ? evaluatePositional(board, perspective)
                                                : evaluateMaterial(board, perspective);
}

SearchResult searchMinimax(const TurnState& root, int depth, Evaluation evaluation,
                           const EarlierPositions& earlier) {
    assert(depth >= 1 && "searchMinimax requires a positive depth");

    SearchResult result;
    result.nodes = 1;

    std::vector<Move> legal;
    const GameStatus status = statusOf(root, legal);
    if (status != GameStatus::Ongoing) {
        result.score = finishedScore(root, status, 0);
        return result;
    }

    Search search(evaluation, root, earlier);
    search.budget.nodes = 1;
    result.score = -kInfinity;
    for (const Move& move : legal) {
        const int score = -negamax(applyTurn(root, move), depth - 1, 1, search);
        if (score > result.score) {
            result.score = score;
            result.bestMove = move;
        }
    }
    result.nodes = search.budget.nodes;
    return result;
}

SearchResult searchAlphaBeta(const TurnState& root, int depth, Evaluation evaluation,
                             const EarlierPositions& earlier) {
    assert(depth >= 1 && "searchAlphaBeta requires a positive depth");

    std::vector<Move> legal;
    const GameStatus status = statusOf(root, legal);
    if (status != GameStatus::Ongoing) {
        SearchResult finished;
        finished.score = finishedScore(root, status, 0);
        finished.nodes = 1;
        return finished;
    }

    Search search(evaluation, root, earlier);
    search.budget.nodes = 1;
    SearchResult result = searchRoot(root, std::move(legal), depth, search, {});
    result.nodes = search.budget.nodes;
    return result;
}

DifficultySettings settingsFor(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy:
            return { Evaluation::Material, 2, 500 };
        case Difficulty::Medium:
            return { Evaluation::Material, 8, 20000 };
        case Difficulty::Hard:
            return { Evaluation::Positional, 14, 200000 };
    }
    return { Evaluation::Material, 2, 500 };
}

SearchResult searchBestMove(const TurnState& root, const DifficultySettings& settings,
                            const std::atomic<bool>* cancel, const EarlierPositions& earlier) {
    assert(settings.maxDepth >= 1 && "searchBestMove requires a positive depth limit");

    std::vector<Move> legal;
    const GameStatus status = statusOf(root, legal);
    if (status != GameStatus::Ongoing) {
        SearchResult finished;
        finished.score = finishedScore(root, status, 0);
        finished.nodes = 1;
        return finished;
    }

    Search search(settings.evaluation, root, earlier);
    Budget& budget = search.budget;
    budget.nodes = 1;
    budget.cancel = cancel;
    SearchResult best;
    for (int depth = 1; depth <= settings.maxDepth; ++depth) {
        // The first iteration is not limited, so there is always a move to return. It visits
        // at most a few dozen positions.
        budget.limit = depth == 1 ? std::numeric_limits<long>::max() : settings.nodeBudget;
        SearchResult iteration = searchRoot(root, legal, depth, search, best.bestMove);
        if (budget.cancelled) {
            // The caller no longer wants an answer, so do not offer a half-searched one.
            best = SearchResult{};
            best.cancelled = true;
            break;
        }
        if (!iteration.bestMove.has_value()) {
            break;
        }
        best = std::move(iteration);
        // A decided game cannot change with more depth. No evaluation comes near this.
        if (std::abs(best.score) > kWinScore / 2) {
            break;
        }
    }
    best.nodes = budget.nodes;
    return best;
}

}  // namespace checkers
