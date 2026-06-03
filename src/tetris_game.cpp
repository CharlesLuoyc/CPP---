#include "tetris_game.hpp"

#include <algorithm>
#include <chrono>

namespace {

using Shape = std::array<Point, 4>;
using Rotations = std::array<Shape, 4>;

constexpr std::array<Rotations, 7> kShapes{{
    Rotations{{
        Shape{{{1, 0}, {1, 1}, {1, 2}, {1, 3}}},
        Shape{{{0, 2}, {1, 2}, {2, 2}, {3, 2}}},
        Shape{{{2, 0}, {2, 1}, {2, 2}, {2, 3}}},
        Shape{{{0, 1}, {1, 1}, {2, 1}, {3, 1}}},
    }},
    Rotations{{
        Shape{{{0, 0}, {0, 1}, {1, 0}, {1, 1}}},
        Shape{{{0, 0}, {0, 1}, {1, 0}, {1, 1}}},
        Shape{{{0, 0}, {0, 1}, {1, 0}, {1, 1}}},
        Shape{{{0, 0}, {0, 1}, {1, 0}, {1, 1}}},
    }},
    Rotations{{
        Shape{{{0, 1}, {1, 0}, {1, 1}, {1, 2}}},
        Shape{{{0, 1}, {1, 1}, {1, 2}, {2, 1}}},
        Shape{{{1, 0}, {1, 1}, {1, 2}, {2, 1}}},
        Shape{{{0, 1}, {1, 0}, {1, 1}, {2, 1}}},
    }},
    Rotations{{
        Shape{{{0, 1}, {0, 2}, {1, 0}, {1, 1}}},
        Shape{{{0, 1}, {1, 1}, {1, 2}, {2, 2}}},
        Shape{{{1, 1}, {1, 2}, {2, 0}, {2, 1}}},
        Shape{{{0, 0}, {1, 0}, {1, 1}, {2, 1}}},
    }},
    Rotations{{
        Shape{{{0, 0}, {0, 1}, {1, 1}, {1, 2}}},
        Shape{{{0, 2}, {1, 1}, {1, 2}, {2, 1}}},
        Shape{{{1, 0}, {1, 1}, {2, 1}, {2, 2}}},
        Shape{{{0, 1}, {1, 0}, {1, 1}, {2, 0}}},
    }},
    Rotations{{
        Shape{{{0, 0}, {1, 0}, {1, 1}, {1, 2}}},
        Shape{{{0, 1}, {0, 2}, {1, 1}, {2, 1}}},
        Shape{{{1, 0}, {1, 1}, {1, 2}, {2, 2}}},
        Shape{{{0, 1}, {1, 1}, {2, 0}, {2, 1}}},
    }},
    Rotations{{
        Shape{{{0, 2}, {1, 0}, {1, 1}, {1, 2}}},
        Shape{{{0, 1}, {1, 1}, {2, 1}, {2, 2}}},
        Shape{{{1, 0}, {1, 1}, {1, 2}, {2, 0}}},
        Shape{{{0, 0}, {0, 1}, {1, 1}, {2, 1}}},
    }},
}};

constexpr std::array<Tetromino, 7> kAllPieces{
    Tetromino::I, Tetromino::O, Tetromino::T, Tetromino::S,
    Tetromino::Z, Tetromino::J, Tetromino::L,
};

int normalizedRotation(int rotation) {
    int result = rotation % 4;
    return result < 0 ? result + 4 : result;
}

}  // namespace

const std::array<Point, 4>& cellsFor(Tetromino type, int rotation) {
    return kShapes[static_cast<int>(type)][normalizedRotation(rotation)];
}

int pieceWidth(Tetromino type, int rotation) {
    int width = 0;
    for (const auto& cell : cellsFor(type, rotation)) {
        width = std::max(width, cell.col + 1);
    }
    return width;
}

int pieceHeight(Tetromino type, int rotation) {
    int height = 0;
    for (const auto& cell : cellsFor(type, rotation)) {
        height = std::max(height, cell.row + 1);
    }
    return height;
}

int pieceId(Tetromino type) {
    return static_cast<int>(type) + 1;
}

const char* pieceName(Tetromino type) {
    switch (type) {
        case Tetromino::I: return "I";
        case Tetromino::O: return "O";
        case Tetromino::T: return "T";
        case Tetromino::S: return "S";
        case Tetromino::Z: return "Z";
        case Tetromino::J: return "J";
        case Tetromino::L: return "L";
    }
    return "?";
}

TetrisGame::TetrisGame()
    : rng_(static_cast<unsigned>(
          std::chrono::steady_clock::now().time_since_epoch().count())) {
    reset();
}

void TetrisGame::reset() {
    board_ = {};
    queue_.clear();
    hold_.reset();
    hold_used_ = false;
    paused_ = false;
    game_over_ = false;
    score_ = 0;
    level_ = 1;
    lines_ = 0;
    fillBag();
    fillBag();
    spawn(takeFromQueue());
}

void TetrisGame::fillBag() {
    auto bag = kAllPieces;
    std::shuffle(bag.begin(), bag.end(), rng_);
    for (auto piece : bag) {
        queue_.push_back(piece);
    }
}

Tetromino TetrisGame::takeFromQueue() {
    if (queue_.size() < kAllPieces.size()) {
        fillBag();
    }
    Tetromino piece = queue_.front();
    queue_.pop_front();
    return piece;
}

void TetrisGame::spawn(Tetromino type) {
    active_ = ActivePiece{
        type,
        0,
        (kWidth - pieceWidth(type, 0)) / 2,
        0,
    };
    hold_used_ = false;
    if (!canPlace(active_)) {
        game_over_ = true;
    }
}

bool TetrisGame::canPlace(const ActivePiece& piece) const {
    for (const auto& offset : cellsFor(piece.type, piece.rotation)) {
        const int row = piece.row + offset.row;
        const int col = piece.col + offset.col;
        if (col < 0 || col >= kWidth || row >= kHeight) {
            return false;
        }
        if (row >= 0 && board_[row][col] != 0) {
            return false;
        }
    }
    return true;
}

bool TetrisGame::tryMove(int d_row, int d_col) {
    if (paused_ || game_over_) {
        return false;
    }
    ActivePiece moved = active_;
    moved.row += d_row;
    moved.col += d_col;
    if (!canPlace(moved)) {
        return false;
    }
    active_ = moved;
    return true;
}

void TetrisGame::moveLeft() {
    tryMove(0, -1);
}

void TetrisGame::moveRight() {
    tryMove(0, 1);
}

bool TetrisGame::softDrop() {
    if (tryMove(1, 0)) {
        score_ += 1;
        return true;
    }
    if (!paused_ && !game_over_) {
        lockActivePiece();
    }
    return false;
}

void TetrisGame::hardDrop() {
    if (paused_ || game_over_) {
        return;
    }
    const int start = active_.row;
    active_.row = ghostRow();
    score_ += (active_.row - start) * 2;
    lockActivePiece();
}

bool TetrisGame::tryRotate(int direction) {
    if (paused_ || game_over_) {
        return false;
    }
    ActivePiece rotated = active_;
    rotated.rotation = normalizedRotation(active_.rotation + direction);

    constexpr std::array<Point, 7> kicks{{
        {0, 0}, {0, -1}, {0, 1}, {0, -2}, {0, 2}, {-1, 0}, {1, 0},
    }};

    for (const auto& kick : kicks) {
        ActivePiece candidate = rotated;
        candidate.row += kick.row;
        candidate.col += kick.col;
        if (canPlace(candidate)) {
            active_ = candidate;
            return true;
        }
    }
    return false;
}

void TetrisGame::rotateClockwise() {
    tryRotate(1);
}

void TetrisGame::rotateCounterClockwise() {
    tryRotate(-1);
}

void TetrisGame::hold() {
    if (paused_ || game_over_ || hold_used_) {
        return;
    }
    const Tetromino current = active_.type;
    if (hold_) {
        spawn(*hold_);
    } else {
        spawn(takeFromQueue());
    }
    hold_ = current;
    hold_used_ = true;
}

void TetrisGame::tick() {
    if (paused_ || game_over_) {
        return;
    }
    if (!tryMove(1, 0)) {
        lockActivePiece();
    }
}

void TetrisGame::togglePause() {
    if (!game_over_) {
        paused_ = !paused_;
    }
}

int TetrisGame::ghostRow() const {
    ActivePiece ghost = active_;
    while (true) {
        ActivePiece next = ghost;
        next.row += 1;
        if (!canPlace(next)) {
            return ghost.row;
        }
        ghost = next;
    }
}

void TetrisGame::lockActivePiece() {
    for (const auto& offset : cellsFor(active_.type, active_.rotation)) {
        const int row = active_.row + offset.row;
        const int col = active_.col + offset.col;
        if (row >= 0 && row < kHeight && col >= 0 && col < kWidth) {
            board_[row][col] = pieceId(active_.type);
        }
    }
    addLineScore(clearLines());
    spawn(takeFromQueue());
}

int TetrisGame::clearLines() {
    int write_row = kHeight - 1;
    int cleared = 0;

    for (int row = kHeight - 1; row >= 0; --row) {
        const bool full = std::all_of(board_[row].begin(), board_[row].end(),
                                      [](int value) { return value != 0; });
        if (full) {
            ++cleared;
            continue;
        }
        if (write_row != row) {
            board_[write_row] = board_[row];
        }
        --write_row;
    }

    for (int row = write_row; row >= 0; --row) {
        board_[row].fill(0);
    }

    return cleared;
}

void TetrisGame::addLineScore(int cleared) {
    if (cleared <= 0) {
        return;
    }
    constexpr std::array<int, 5> kScores{{0, 100, 300, 500, 800}};
    score_ += kScores[cleared] * level_;
    lines_ += cleared;
    level_ = 1 + lines_ / 10;
}

int TetrisGame::dropIntervalMs() const {
    return std::max(70, 820 - (level_ - 1) * 65);
}
