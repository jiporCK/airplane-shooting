// #include <ncurses.h>

#ifdef _WIN32
#include <curses.h>
#else
#include <ncurses.h>
#endif

#include <vector>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <cstdio>

struct Bullet {
    int x, y;
};

struct Alien {
    int x, y;
};

static std::string highScorePath() {
    const char* home = std::getenv("HOME");
    std::string base = home ? std::string(home) : std::string(".");
    return base + "/.airplane_shooter_highscore";
}

static int loadHighScore() {
    std::ifstream f(highScorePath());
    int hs = 0;
    if (f.good()) f >> hs;
    return hs;
}

static void saveHighScore(int score) {
    std::ofstream f(highScorePath());
    if (f.good()) f << score;
}

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    initscr();
    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_CYAN, COLOR_BLACK);   // plane
        init_pair(2, COLOR_RED, COLOR_BLACK);    // aliens
        init_pair(3, COLOR_YELLOW, COLOR_BLACK); // bullets
        init_pair(4, COLOR_GREEN, COLOR_BLACK);  // score/UI
        init_pair(5, COLOR_WHITE, COLOR_BLACK);
    }
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

    int highScore = loadHighScore();

    bool running = true;
    while (running) {
        int height, width;
        getmaxyx(stdscr, height, width);
        if (height < 12) height = 12;
        if (width < 30) width = 30;

        const int topMargin = 2;      // reserved rows for HUD
        const int bottomBound = height - 2;

        int planeX = width / 2;
        const int planeY = bottomBound;

        std::vector<Bullet> bullets;
        std::vector<Alien> aliens;

        int score = 0;
        int frame = 0;
        int spawnInterval = 20;   // frames between spawns, shrinks over time
        int alienStep = 6;        // frames between alien downward moves
        bool alive = true;
        bool quitAll = false;

        // ---- gameplay loop ----
        while (alive) {
            getmaxyx(stdscr, height, width);
            erase();

            // handle input
            int ch;
            while ((ch = getch()) != ERR) {
                switch (ch) {
                    case KEY_LEFT:
                    case 'a':
                    case 'A':
                        if (planeX > 1) planeX--;
                        break;
                    case KEY_RIGHT:
                    case 'd':
                    case 'D':
                        if (planeX < width - 2) planeX++;
                        break;
                    case ' ':
                        bullets.push_back({planeX, planeY - 1});
                        break;
                    case 'q':
                    case 'Q':
                        alive = false;
                        quitAll = true;
                        break;
                }
            }

            // spawn aliens
            if (frame % spawnInterval == 0) {
                int ax = 1 + std::rand() % (width - 2);
                aliens.push_back({ax, topMargin});
            }

            // move bullets
            for (auto& b : bullets) b.y--;
            bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                          [&](const Bullet& b) { return b.y <= topMargin - 1; }),
                          bullets.end());

            // move aliens
            if (frame % alienStep == 0) {
                for (auto& a : aliens) a.y++;
            }

            // check aliens reaching the bottom or hitting the plane -> game over
            for (auto& a : aliens) {
                if (a.y >= planeY) {
                    alive = false;
                }
            }

            // collisions: bullet vs alien
            for (size_t bi = 0; bi < bullets.size(); ++bi) {
                for (size_t ai = 0; ai < aliens.size(); ++ai) {
                    if (bullets[bi].x == aliens[ai].x && bullets[bi].y == aliens[ai].y) {
                        aliens.erase(aliens.begin() + ai);
                        bullets.erase(bullets.begin() + bi);
                        score += 10;
                        --bi;
                        break;
                    }
                }
            }

            // difficulty ramp
            if (score > 0 && score % 100 == 0) {
                spawnInterval = std::max(8, 20 - score / 100);
                alienStep = std::max(2, 6 - score / 200);
            }

            if (score > highScore) highScore = score;

            // ---- draw ----
            attron(COLOR_PAIR(4));
            mvprintw(0, 2, "SCORE: %d", score);
            mvprintw(0, width / 2 - 6, "HIGH SCORE: %d", highScore);
            attroff(COLOR_PAIR(4));
            attron(COLOR_PAIR(5));
            mvprintw(1, 2, "[A/D or arrows] move  [SPACE] shoot  [Q] quit");
            attroff(COLOR_PAIR(5));

            // border for play area
            attron(COLOR_PAIR(5));
            for (int x = 0; x < width; ++x) {
                mvaddch(topMargin - 1, x, '-');
            }
            attroff(COLOR_PAIR(5));

            attron(COLOR_PAIR(2));
            for (auto& a : aliens) {
                mvaddch(a.y, a.x, 'W');
            }
            attroff(COLOR_PAIR(2));

            attron(COLOR_PAIR(3));
            for (auto& b : bullets) {
                mvaddch(b.y, b.x, '|');
            }
            attroff(COLOR_PAIR(3));

            attron(COLOR_PAIR(1) | A_BOLD);
            if (planeX - 1 >= 0) mvaddch(planeY, planeX - 1, '<');
            mvaddch(planeY, planeX, '^');
            if (planeX + 1 < width) mvaddch(planeY, planeX + 1, '>');
            attroff(COLOR_PAIR(1) | A_BOLD);

            refresh();
            napms(60);
            frame++;
        }

        if (quitAll) {
            running = false;
            break;
        }

        if (score > highScore) {
            highScore = score;
        }
        saveHighScore(highScore);

        // ---- game over screen ----
        bool waitingChoice = true;
        while (waitingChoice) {
            getmaxyx(stdscr, height, width);
            erase();
            attron(COLOR_PAIR(2) | A_BOLD);
            mvprintw(height / 2 - 2, width / 2 - 5, "GAME OVER");
            attroff(COLOR_PAIR(2) | A_BOLD);
            attron(COLOR_PAIR(4));
            mvprintw(height / 2, width / 2 - 9, "SCORE: %d   HIGH: %d", score, highScore);
            attroff(COLOR_PAIR(4));
            mvprintw(height / 2 + 2, width / 2 - 14, "Press R to restart, Q to quit");
            refresh();

            nodelay(stdscr, FALSE); // block while waiting for a decision
            int ch = getch();
            nodelay(stdscr, TRUE);
            if (ch == 'r' || ch == 'R') {
                waitingChoice = false; // loop outer while(running) restarts
            } else if (ch == 'q' || ch == 'Q') {
                waitingChoice = false;
                running = false;
            }
        }
    }

    endwin();
    return 0;
}
