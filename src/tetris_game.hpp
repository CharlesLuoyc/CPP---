#pragma once

#include <array>
#include <deque>
#include <optional>
#include <random>
#include <vector>

enum class Tetromino { I, O, T, S, Z, J, L };

struct Point {
    int row = 0;
    int col = 0;
};

struct ActivePiece {
    Tetromino type = Tetromino::I;
    int row = 0;
    int col = 0;
    int rotation = 0;
};

class TetrisGame {
public:
    static constexpr int kWidth = 10;
    static constexpr int kHeight = 22;
    static constexpr int kHiddenRows = 2;
    static constexpr int kVisibleHeight = kHeight - kHiddenRows;

    TetrisGame();

    void reset();
    void moveLeft();
    void moveRight();
    bool softDrop();
    void hardDrop();
    void rotateClockwise();
    void rotateCounterClockwise();
    void hold();
    void tick();
    void togglePause();

    bool isGameOver() const { return game_over_; }
    bool isPaused() const { return paused_; }
    int score() const { return score_; }
    int level() const { return level_; }
    int lines() const { return lines_; }
    int dropIntervalMs() const;

    const ActivePiece& active() const { return active_; }
    Tetromino nextPiece() const { return queue_.front(); }
    std::optional<Tetromino> heldPiece() const { return hold_; }
    int cell(int row, int col) const { return board_[row][col]; }
    int ghostRow() const;

    bool canPlace(const ActivePiece& piece) const;

private:
    using Board = std::array<std::array<int, kWidth>, kHeight>;

    void fillBag();
    Tetromino takeFromQueue();
    void spawn(Tetromino type);
    void lockActivePiece();
    int clearLines();
    void addLineScore(int cleared);
    bool tryMove(int d_row, int d_col);
    bool tryRotate(int direction);

    Board board_{};
    ActivePiece active_{};
    std::deque<Tetromino> queue_;
    std::optional<Tetromino> hold_;
    bool hold_used_ = false;
    bool paused_ = false;
    bool game_over_ = false;
    int score_ = 0;
    int level_ = 1;
    int lines_ = 0;
    std::mt19937 rng_;
};

const std::array<Point, 4>& cellsFor(Tetromino type, int rotation);
int pieceWidth(Tetromino type, int rotation);
int pieceHeight(Tetromino type, int rotation);
int pieceId(Tetromino type);
const char* pieceName(Tetromino type);
