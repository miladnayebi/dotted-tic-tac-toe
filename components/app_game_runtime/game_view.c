// SPDX-License-Identifier: Apache-2.0
/* Scene in dot-matrix style: black screen, dot-matrix text, a
 * fine-line grid, white dotted X and orange dotted O. */
#include <math.h>
#include <stdio.h>
#include "private/dot_draw.h"
#include "private/game_view.h"

/* Palette. */
#define COLOUR_WHITE ((Color){255, 255, 255, 255})
#define COLOUR_ORANGE ((Color){255, 76, 0, 255})
#define COLOUR_GREY ((Color){150, 150, 150, 255})
#define COLOUR_LINE ((Color){80, 80, 80, 255})
#define COLOUR_DIM ((Color){85, 85, 85, 255})
#define COLOUR_PREVIEW ((Color){50, 50, 50, 255})

#define PI_F 3.14159265f

enum {
    SCREEN_CENTRE = 240,
    RING_DOTS = 60,
    RING_MAJOR_EVERY = 5,
    RING_RADIUS = 226,      /**< Near the edge, clear of the status text. */
    RING_DOT = 8,
    RING_DOT_MAJOR = 11,
    GRID_INSET = 6,
    MARK_DOT = 10,
    MARK_HALF = 35,          /**< X arm and O radius in pixels. */
    X_ARM_DOTS = 3,          /**< Dots from the centre to each tip. */
    X_DOTS = 4 * X_ARM_DOTS + 1,
    O_DOTS = 14,
    DRAW_IN_TICKS = 6,       /**< A new mark appears dot by dot over this. */
    STATUS_TOP = 52,
    SCORE_TOP = 412,
    TITLE_TOP = 118,
    HINT_TOP = 390,
    BUTTON_ROUND_SEGMENTS = 8,
    TEXT_BUFFER = 32,
};
#define STATUS_PITCH 4.5f
#define SCORE_PITCH 3.5f
#define TITLE_PITCH 5.0f
#define BUTTON_PITCH 4.0f
#define HINT_PITCH 3.0f
#define BUTTON_ROUNDNESS 0.5f

static Color mark_colour(app_game_mark_t mark)
{
    return mark == APP_GAME_MARK_O ? COLOUR_ORANGE : COLOUR_WHITE;
}

/* Only the orange hold progress is drawn; there is no idle ring. */
static void draw_hold_ring(const app_game_snapshot_t *s)
{
    int lit = 0;
    if (s->hold_ticks > APP_GAME_HOLD_FEEDBACK_TICKS) {
        const int span = APP_GAME_HOLD_TICKS - APP_GAME_HOLD_FEEDBACK_TICKS;
        lit = (s->hold_ticks - APP_GAME_HOLD_FEEDBACK_TICKS) * RING_DOTS / span;
    }
    for (int i = 0; i < lit && i < RING_DOTS; ++i) {
        const float angle = 2.0f * PI_F * (float)i / RING_DOTS - PI_F / 2.0f;
        const float size = i % RING_MAJOR_EVERY == 0 ? RING_DOT_MAJOR : RING_DOT;
        dot_draw_dot(SCREEN_CENTRE + RING_RADIUS * cosf(angle), SCREEN_CENTRE + RING_RADIUS * sinf(angle),
                     size, COLOUR_ORANGE);
    }
}

static void draw_grid(void)
{
    const int span = APP_GAME_BOARD_CELL * APP_GAME_SIZE;
    for (int k = 1; k < APP_GAME_SIZE; ++k) {
        const int x = APP_GAME_BOARD_LEFT + k * APP_GAME_BOARD_CELL;
        const int y = APP_GAME_BOARD_TOP + k * APP_GAME_BOARD_CELL;
        DrawLine(x, APP_GAME_BOARD_TOP + GRID_INSET, x, APP_GAME_BOARD_TOP + span - GRID_INSET, COLOUR_LINE);
        DrawLine(APP_GAME_BOARD_LEFT + GRID_INSET, y, APP_GAME_BOARD_LEFT + span - GRID_INSET, y, COLOUR_LINE);
    }
}

/* Dot `index` of an X, in drawing order: one diagonal, then the other. */
static Vector2 x_dot(int index)
{
    const float step = (float)MARK_HALF / X_ARM_DOTS;
    const int diagonal = 2 * X_ARM_DOTS + 1;
    if (index < diagonal) {
        const float d = (float)(index - X_ARM_DOTS) * step;
        return (Vector2) {
            d, d
        };
    }
    int k = index - diagonal - X_ARM_DOTS;  /* -3..-1, then 1..3 skipping the centre */
    if (k >= 0) {
        ++k;
    }
    return (Vector2) {
        -(float)k * step, (float)k * step
    };
}

static Vector2 o_dot(int index)
{
    const float angle = 2.0f * PI_F * (float)index / O_DOTS - PI_F / 2.0f;
    return (Vector2) {
        MARK_HALF * cosf(angle), MARK_HALF * sinf(angle)
    };
}

static void draw_mark(app_game_mark_t mark, int cell, int visible, Color colour)
{
    const float cx = APP_GAME_BOARD_LEFT + (cell % APP_GAME_SIZE + 0.5f) * APP_GAME_BOARD_CELL;
    const float cy = APP_GAME_BOARD_TOP + (cell / APP_GAME_SIZE + 0.5f) * APP_GAME_BOARD_CELL;
    const int total = mark == APP_GAME_MARK_X ? X_DOTS : O_DOTS;
    if (visible > total) {
        visible = total;
    }
    for (int i = 0; i < visible; ++i) {
        const Vector2 p = mark == APP_GAME_MARK_X ? x_dot(i) : o_dot(i);
        dot_draw_dot(cx + p.x, cy + p.y, MARK_DOT, colour);
    }
}

static bool in_win_line(const app_game_snapshot_t *s, int cell)
{
    for (int k = 0; k < APP_GAME_SIZE; ++k) {
        if (s->win_cells[k] == cell) {
            return true;
        }
    }
    return false;
}

static void draw_board(const app_game_snapshot_t *s)
{
    draw_grid();
    const bool over = s->phase == APP_GAME_PHASE_OVER;
    for (int cell = 0; cell < APP_GAME_CELLS; ++cell) {
        const app_game_mark_t mark = (app_game_mark_t)s->board[cell];
        if (mark == APP_GAME_MARK_NONE) {
            continue;
        }
        const uint32_t age = s->tick - s->placed_tick[cell];
        const int total = mark == APP_GAME_MARK_X ? X_DOTS : O_DOTS;
        const int visible = (int)((age + 1U) * (uint32_t)total / DRAW_IN_TICKS);
        const bool dimmed = over && (s->winner == APP_GAME_MARK_NONE || !in_win_line(s, cell));
        draw_mark(mark, cell, visible, dimmed ? COLOUR_DIM : mark_colour(mark));
    }
    if (s->pressed_cell != APP_GAME_NO_CELL) {
        draw_mark(s->turn, s->pressed_cell, X_DOTS, COLOUR_PREVIEW);
    }
}

static const char *status_text(const app_game_snapshot_t *s, Color *colour)
{
    const bool solo = s->mode == APP_GAME_MODE_ONE_PLAYER;
    if (s->phase == APP_GAME_PHASE_OVER) {
        *colour = s->winner == APP_GAME_MARK_NONE ? COLOUR_GREY : mark_colour(s->winner);
        if (s->winner == APP_GAME_MARK_NONE) {
            return "Draw";
        }
        if (solo) {
            return s->winner == APP_GAME_MARK_X ? "You win" : "I win";
        }
        return s->winner == APP_GAME_MARK_X ? "X wins" : "O wins";
    }
    *colour = mark_colour(s->turn);
    if (solo) {
        return s->turn == APP_GAME_MARK_X ? "Your turn" : "My turn";
    }
    return s->turn == APP_GAME_MARK_X ? "X to play" : "O to play";
}

static void draw_game(const app_game_snapshot_t *s)
{
    Color colour;
    const char *status = status_text(s, &colour);
    dot_draw_text_centred(status, SCREEN_CENTRE, STATUS_TOP, STATUS_PITCH, colour);
    draw_board(s);

    char score[TEXT_BUFFER];
    if (s->mode == APP_GAME_MODE_ONE_PLAYER) {
        snprintf(score, sizeof(score), "You %u - %u Me", (unsigned)s->score_x, (unsigned)s->score_o);
    } else {
        snprintf(score, sizeof(score), "X %u - %u O", (unsigned)s->score_x, (unsigned)s->score_o);
    }
    dot_draw_text_centred(score, SCREEN_CENTRE, SCORE_TOP, SCORE_PITCH, COLOUR_GREY);
}

static void draw_menu(const app_game_snapshot_t *s)
{
    static const char *const labels[APP_GAME_MODE_COUNT] = {"1 player", "2 players"};
    dot_draw_text_centred("Tic Tac Toe", SCREEN_CENTRE, TITLE_TOP, TITLE_PITCH, COLOUR_WHITE);
    for (int button = 0; button < APP_GAME_MODE_COUNT; ++button) {
        const bool pressed = s->pressed_button == button;
        const Rectangle rec = {
            APP_GAME_BUTTON_LEFT, (float)app_game_button_top(button), APP_GAME_BUTTON_W, APP_GAME_BUTTON_H
        };
        DrawRectangleRoundedLines(rec, BUTTON_ROUNDNESS, BUTTON_ROUND_SEGMENTS, pressed ? COLOUR_ORANGE : COLOUR_LINE);
        const float text_top = rec.y + (rec.height - 6.0f * BUTTON_PITCH) * 0.5f;
        dot_draw_text_centred(labels[button], SCREEN_CENTRE, text_top, BUTTON_PITCH,
                              pressed ? COLOUR_ORANGE : COLOUR_WHITE);
    }
    dot_draw_text_centred("hold for menu", SCREEN_CENTRE, HINT_TOP, HINT_PITCH, COLOUR_GREY);
}

void game_view_draw(const app_game_snapshot_t *state)
{
    ClearBackground(BLACK);
    draw_hold_ring(state);
    if (state->phase == APP_GAME_PHASE_MENU) {
        draw_menu(state);
    } else {
        draw_game(state);
    }
}
