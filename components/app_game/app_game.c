// SPDX-License-Identifier: Apache-2.0
/* Tic tac toe model: menu, rounds, scores, taps and holds. No drawing here. */
#include <stdlib.h>
#include "app_game_priv.h"

enum { RANDOM_SEED = 0x7A3C915DU };

struct app_game {
    app_game_config_t config;
    app_game_snapshot_t state;
    app_game_mark_t round_starter;  /**< Alternates every round. */
    uint32_t press_x;               /**< Where the current press began. */
    uint32_t press_y;
    bool hold_consumed;             /**< Press already acted on as a hold. */
    uint32_t over_tick;             /**< Tick the last round ended. */
    uint32_t device_wait;           /**< Ticks the device has been thinking. */
    uint32_t random_state;
};

static int cell_at(int32_t x, int32_t y)
{
    const int32_t col = x - APP_GAME_BOARD_LEFT;
    const int32_t row = y - APP_GAME_BOARD_TOP;
    const int32_t span = APP_GAME_BOARD_CELL * APP_GAME_SIZE;
    if (col < 0 || row < 0 || col >= span || row >= span) {
        return APP_GAME_NO_CELL;
    }
    return (int)(row / APP_GAME_BOARD_CELL) * APP_GAME_SIZE + (int)(col / APP_GAME_BOARD_CELL);
}

static int button_at(int32_t x, int32_t y)
{
    if (x < APP_GAME_BUTTON_LEFT || x >= APP_GAME_BUTTON_LEFT + APP_GAME_BUTTON_W) {
        return APP_GAME_NO_BUTTON;
    }
    for (int button = 0; button < APP_GAME_MODE_COUNT; ++button) {
        const int32_t top = app_game_button_top(button);
        if (y >= top && y < top + APP_GAME_BUTTON_H) {
            return button;
        }
    }
    return APP_GAME_NO_BUTTON;
}

static bool is_device_turn(const struct app_game *game)
{
    return game->state.phase == APP_GAME_PHASE_PLAYING &&
           game->state.mode == APP_GAME_MODE_ONE_PLAYER &&
           game->state.turn == APP_GAME_MARK_O;
}

static void start_round(struct app_game *game)
{
    app_game_snapshot_t *s = &game->state;
    for (int i = 0; i < APP_GAME_CELLS; ++i) {
        s->board[i] = APP_GAME_MARK_NONE;
        s->placed_tick[i] = 0;
    }
    s->phase = APP_GAME_PHASE_PLAYING;
    s->turn = game->round_starter;
    s->winner = APP_GAME_MARK_NONE;
    game->round_starter = game->round_starter == APP_GAME_MARK_X ? APP_GAME_MARK_O : APP_GAME_MARK_X;
    game->device_wait = 0;
    s->device_thinking = is_device_turn(game);
}

static void start_match(struct app_game *game, app_game_mode_t mode)
{
    game->state.mode = mode;
    game->state.score_x = 0;
    game->state.score_o = 0;
    game->state.draws = 0;
    game->round_starter = APP_GAME_MARK_X;
    start_round(game);
}

static void go_to_menu(struct app_game *game)
{
    game->state.phase = APP_GAME_PHASE_MENU;
    game->state.device_thinking = false;
}

static void place(struct app_game *game, int cell)
{
    app_game_snapshot_t *s = &game->state;
    s->board[cell] = (uint8_t)s->turn;
    s->placed_tick[cell] = s->tick;
    s->winner = app_game_rules_winner(s->board, s->win_cells);
    if (s->winner != APP_GAME_MARK_NONE || app_game_rules_full(s->board)) {
        if (s->winner == APP_GAME_MARK_X) {
            ++s->score_x;
        } else if (s->winner == APP_GAME_MARK_O) {
            ++s->score_o;
        } else {
            ++s->draws;
        }
        s->phase = APP_GAME_PHASE_OVER;
        game->over_tick = s->tick;
        s->device_thinking = false;
        return;
    }
    s->turn = s->turn == APP_GAME_MARK_X ? APP_GAME_MARK_O : APP_GAME_MARK_X;
    game->device_wait = 0;
    s->device_thinking = is_device_turn(game);
}

/* A short press released: act on where it began. */
static void handle_tap(struct app_game *game)
{
    app_game_snapshot_t *s = &game->state;
    switch (s->phase) {
    case APP_GAME_PHASE_MENU: {
        const int button = button_at((int32_t)game->press_x, (int32_t)game->press_y);
        if (button != APP_GAME_NO_BUTTON && button == button_at(s->pointer_x, s->pointer_y)) {
            start_match(game, (app_game_mode_t)button);
        }
        break;
    }
    case APP_GAME_PHASE_PLAYING: {
        const int cell = cell_at((int32_t)game->press_x, (int32_t)game->press_y);
        if (cell != APP_GAME_NO_CELL && s->board[cell] == APP_GAME_MARK_NONE && !is_device_turn(game)) {
            place(game, cell);
        }
        break;
    }
    case APP_GAME_PHASE_OVER:
        if (s->tick - game->over_tick >= APP_GAME_OVER_LOCK_TICKS) {
            start_round(game);
        }
        break;
    }
}

app_game_err_t app_game_create(const app_game_config_t *config, app_game_handle_t *ret_handle)
{
    if (!ret_handle) {
        return APP_GAME_INVALID_ARGUMENT;
    }
    *ret_handle = NULL;
    if (!config || !config->width || !config->height) {
        return APP_GAME_INVALID_ARGUMENT;
    }
    app_game_handle_t game = calloc(1, sizeof(*game));
    if (!game) {
        return APP_GAME_NO_MEMORY;
    }
    game->config = *config;
    app_game_reset(game);
    *ret_handle = game;
    return APP_GAME_OK;
}

void app_game_destroy(app_game_handle_t *handle)
{
    if (handle) {
        free(*handle);
        *handle = NULL;
    }
}

void app_game_reset(app_game_handle_t game)
{
    if (!game) {
        return;
    }
    game->state = (app_game_snapshot_t) {
        0
    };
    game->state.phase = APP_GAME_PHASE_MENU;
    game->state.pressed_cell = APP_GAME_NO_CELL;
    game->state.pressed_button = APP_GAME_NO_BUTTON;
    game->round_starter = APP_GAME_MARK_X;
    game->hold_consumed = false;
    game->over_tick = 0;
    game->device_wait = 0;
    game->random_state = RANDOM_SEED;
}

void app_game_set_paused(app_game_handle_t game, bool paused)
{
    if (game) {
        game->state.paused = paused;
    }
}

void app_game_set_pointer(app_game_handle_t game, int32_t x, int32_t y, bool pressed)
{
    if (!game) {
        return;
    }
    app_game_snapshot_t *s = &game->state;
    const bool was_down = s->pointer_down;
    s->pointer_x = x < 0 ? 0 : (x >= game->config.width ? game->config.width - 1 : x);
    s->pointer_y = y < 0 ? 0 : (y >= game->config.height ? game->config.height - 1 : y);
    s->pointer_down = pressed;

    if (pressed && !was_down) {
        game->press_x = (uint32_t)s->pointer_x;
        game->press_y = (uint32_t)s->pointer_y;
        game->hold_consumed = false;
        s->hold_ticks = 0;
    } else if (!pressed && was_down) {
        if (!game->hold_consumed && !s->paused) {
            handle_tap(game);
        }
        s->hold_ticks = 0;
    }

    /* Press feedback follows the finger while it is down. */
    s->pressed_cell = APP_GAME_NO_CELL;
    s->pressed_button = APP_GAME_NO_BUTTON;
    if (pressed && !game->hold_consumed) {
        if (s->phase == APP_GAME_PHASE_MENU) {
            s->pressed_button = (int8_t)button_at(s->pointer_x, s->pointer_y);
        } else if (s->phase == APP_GAME_PHASE_PLAYING && !is_device_turn(game)) {
            const int cell = cell_at(s->pointer_x, s->pointer_y);
            if (cell != APP_GAME_NO_CELL && s->board[cell] == APP_GAME_MARK_NONE) {
                s->pressed_cell = (int8_t)cell;
            }
        }
    }
}

void app_game_update(app_game_handle_t game)
{
    if (!game || game->state.paused) {
        return;
    }
    app_game_snapshot_t *s = &game->state;
    ++s->tick;
    /* Mix time into the opponent's randomness so replays stay deterministic
     * but rounds started at different moments differ. */
    game->random_state ^= s->tick;

    if (s->pointer_down && !game->hold_consumed && s->phase != APP_GAME_PHASE_MENU) {
        ++s->hold_ticks;
        if (s->hold_ticks >= APP_GAME_HOLD_TICKS) {
            game->hold_consumed = true;
            s->hold_ticks = 0;
            s->pressed_cell = APP_GAME_NO_CELL;
            go_to_menu(game);
        }
    }

    if (is_device_turn(game) && ++game->device_wait >= APP_GAME_DEVICE_DELAY_TICKS) {
        const int cell = app_game_ai_choose(s->board, APP_GAME_MARK_O, &game->random_state);
        if (cell != APP_GAME_NO_CELL) {
            place(game, cell);
        }
    }
}

app_game_snapshot_t app_game_read(app_game_handle_t game)
{
    return game ? game->state : (app_game_snapshot_t) {
        0
    };
}
