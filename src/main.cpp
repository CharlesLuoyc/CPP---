#include "tetris_game.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

#include <atomic>
#include <chrono>
#include <string>
#include <thread>

using namespace ftxui;

namespace {

Color colorFor(Tetromino type) {
    switch (type) {
        case Tetromino::I: return Color::Cyan;
        case Tetromino::O: return Color::Yellow;
        case Tetromino::T: return Color::Magenta;
        case Tetromino::S: return Color::Green;
        case Tetromino::Z: return Color::Red;
        case Tetromino::J: return Color::Blue;
        case Tetromino::L: return Color(255, 150, 40);
    }
    return Color::White;
}

bool activeCell(const TetrisGame& game, int row, int col) {
    const auto& piece = game.active();
    for (const auto& offset : cellsFor(piece.type, piece.rotation)) {
        if (piece.row + offset.row == row && piece.col + offset.col == col) {
            return true;
        }
    }
    return false;
}

bool ghostCell(const TetrisGame& game, int row, int col) {
    const auto& piece = game.active();
    const int ghost_row = game.ghostRow();
    for (const auto& offset : cellsFor(piece.type, piece.rotation)) {
        if (ghost_row + offset.row == row && piece.col + offset.col == col) {
            return true;
        }
    }
    return false;
}

Element block(Color color) {
    return text("  ") | bgcolor(color);
}

Element renderBoard(const TetrisGame& game) {
    Elements rows;
    for (int row = TetrisGame::kHiddenRows; row < TetrisGame::kHeight; ++row) {
        Elements cells;
        for (int col = 0; col < TetrisGame::kWidth; ++col) {
            const int fixed = game.cell(row, col);
            if (fixed != 0) {
                cells.push_back(block(colorFor(static_cast<Tetromino>(fixed - 1))));
            } else if (activeCell(game, row, col)) {
                cells.push_back(block(colorFor(game.active().type)));
            } else if (ghostCell(game, row, col)) {
                cells.push_back(text("[]") | color(colorFor(game.active().type)) | dim);
            } else {
                cells.push_back(text(" .") | color(Color::GrayDark));
            }
        }
        rows.push_back(hbox(std::move(cells)));
    }
    return vbox(std::move(rows)) | border | color(Color::GrayLight);
}

Element renderMiniPiece(std::optional<Tetromino> piece, const std::string& title) {
    Elements rows;
    rows.push_back(text(" " + title + " ") | bold | center);
    rows.push_back(separator());

    if (!piece) {
        rows.push_back(text(" empty ") | center | dim);
        rows.push_back(text(""));
        return vbox(std::move(rows));
    }

    const int width = std::max(4, pieceWidth(*piece, 0));
    const int height = std::max(3, pieceHeight(*piece, 0));
    const Color color = colorFor(*piece);

    for (int row = 0; row < height; ++row) {
        Elements line;
        for (int col = 0; col < width; ++col) {
            bool filled = false;
            for (const auto& offset : cellsFor(*piece, 0)) {
                filled = filled || (offset.row == row && offset.col == col);
            }
            line.push_back(filled ? block(color) : text("  "));
        }
        rows.push_back(hbox(std::move(line)) | center);
    }
    return vbox(std::move(rows));
}

Element renderStats(const TetrisGame& game) {
    return vbox({
        text(" SCORE ") | bold | center,
        text(std::to_string(game.score())) | center,
        separator(),
        text(" LEVEL ") | bold | center,
        text(std::to_string(game.level())) | center,
        separator(),
        text(" LINES ") | bold | center,
        text(std::to_string(game.lines())) | center,
        separator(),
        text(" ACTIVE ") | bold | center,
        text(pieceName(game.active().type)) | center,
    });
}

Element renderHelp() {
    return vbox({
        text(" KEYS ") | bold | center,
        separator(),
        text("Left/Right move"),
        text("Up / X rotate"),
        text("Z rotate back"),
        text("Down soft drop"),
        text("Space hard drop"),
        text("C hold piece"),
        text("P pause"),
        text("R restart"),
        text("Q / Esc quit"),
    });
}

Element renderGame(const TetrisGame& game) {
    Element board = renderBoard(game);
    Element side = vbox({
        renderMiniPiece(game.nextPiece(), "NEXT") | border,
        text(""),
        renderMiniPiece(game.heldPiece(), "HOLD") | border,
        text(""),
        renderStats(game) | border,
        text(""),
        renderHelp() | border,
    });

    Element layout = hbox({
        board,
        text("  "),
        side,
    }) | center;

    if (game.isPaused() && !game.isGameOver()) {
        layout = vbox({
            text(" PAUSED ") | bold | center | color(Color::Yellow),
            text(""),
            layout,
        }) | center;
    }

    if (game.isGameOver()) {
        layout = vbox({
            text(" GAME OVER ") | bold | center | color(Color::Red),
            text(" Press R to restart or Q to quit ") | center | dim,
            text(""),
            layout,
        }) | center;
    }

    return layout;
}

}  // namespace

int main() {
    TetrisGame game;
    auto screen = ScreenInteractive::Fullscreen();

    std::atomic<bool> running{true};
    std::thread ticker([&] {
        while (running.load(std::memory_order_relaxed)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            screen.PostEvent(Event::Custom);
        }
    });

    auto next_gravity = std::chrono::steady_clock::now() +
                        std::chrono::milliseconds(game.dropIntervalMs());
    auto component = Renderer([&] { return renderGame(game); });

    component |= CatchEvent([&](Event event) {
        if (event == Event::Custom) {
            const auto now = std::chrono::steady_clock::now();
            if (now >= next_gravity) {
                game.tick();
                next_gravity = now + std::chrono::milliseconds(game.dropIntervalMs());
            }
            return true;
        }

        if (event == Event::Escape || event == Event::Character('q') ||
            event == Event::Character('Q')) {
            running.store(false, std::memory_order_relaxed);
            screen.Exit();
            return true;
        }

        if (event == Event::Character('r') || event == Event::Character('R')) {
            game.reset();
            next_gravity = std::chrono::steady_clock::now() +
                           std::chrono::milliseconds(game.dropIntervalMs());
            return true;
        }

        if (event == Event::Character('p') || event == Event::Character('P')) {
            game.togglePause();
            return true;
        }

        if (game.isPaused() || game.isGameOver()) {
            return false;
        }

        if (event == Event::ArrowLeft) {
            game.moveLeft();
            return true;
        }
        if (event == Event::ArrowRight) {
            game.moveRight();
            return true;
        }
        if (event == Event::ArrowDown) {
            game.softDrop();
            next_gravity = std::chrono::steady_clock::now() +
                           std::chrono::milliseconds(game.dropIntervalMs());
            return true;
        }
        if (event == Event::ArrowUp || event == Event::Character('x') ||
            event == Event::Character('X')) {
            game.rotateClockwise();
            return true;
        }
        if (event == Event::Character('z') || event == Event::Character('Z')) {
            game.rotateCounterClockwise();
            return true;
        }
        if (event == Event::Character('c') || event == Event::Character('C')) {
            game.hold();
            return true;
        }
        if (event == Event::Character(' ')) {
            game.hardDrop();
            next_gravity = std::chrono::steady_clock::now() +
                           std::chrono::milliseconds(game.dropIntervalMs());
            return true;
        }

        return false;
    });

    screen.Loop(component);

    running.store(false, std::memory_order_relaxed);
    if (ticker.joinable()) {
        ticker.join();
    }
    return 0;
}
