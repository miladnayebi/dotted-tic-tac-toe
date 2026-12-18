// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Opaque tic tac toe model owned by one loop; no concurrent or ISR access.
 * Lifecycle and timing contracts: ../README.md. */
typedef struct app_game *app_game_handle_t;

typedef enum {
    APP_GAME_OK = 0,
    APP_GAME_INVALID_ARGUMENT,
    APP_GAME_NO_MEMORY,
} app_game_err_t;

typedef enum {
    APP_GAME_PHASE_MENU = 0,   /**< Choosing 1 or 2 players. */
    APP_GAME_PHASE_PLAYING,    /**< A round in progress. */
    APP_GAME_PHASE_OVER,       /**< Round finished; a tap starts the next one. */
} app_game_phase_t;

typedef enum {
    APP_GAME_MODE_ONE_PLAYER = 0,  /**< Player is X, the device plays O. */
    APP_GAME_MODE_TWO_PLAYERS,     /**< Two people share the screen. */
    APP_GAME_MODE_COUNT,
} app_game_mode_t;

typedef enum {
    APP_GAME_MARK_NONE = 0,
    APP_GAME_MARK_X,
    APP_GAME_MARK_O,
} app_game_mark_t;

/* Shared screen layout in pixels for a 480 x 480 viewport. The model hit-tests
 * against it and the view draws from it, so both always agree. */
enum {
    APP_GAME_SIZE = 3,
    APP_GAME_CELLS = APP_GAME_SIZE * APP_GAME_SIZE,
    APP_GAME_NO_CELL = -1,
    APP_GAME_BOARD_CELL = 100,
    APP_GAME_BOARD_CX = 240,
    APP_GAME_BOARD_CY = 245,
    APP_GAME_BOARD_LEFT = APP_GAME_BOARD_CX - APP_GAME_BOARD_CELL * APP_GAME_SIZE / 2,
    APP_GAME_BOARD_TOP = APP_GAME_BOARD_CY - APP_GAME_BOARD_CELL * APP_GAME_SIZE / 2,
    APP_GAME_BUTTON_W = 240,
    APP_GAME_BUTTON_H = 60,
    APP_GAME_BUTTON_LEFT = 240 - APP_GAME_BUTTON_W / 2,
    APP_GAME_BUTTON_TOP = 205,  /**< Top of the 1 player button. */
    APP_GAME_BUTTON_GAP = 22,   /**< Vertical gap between the two buttons. */
    APP_GAME_NO_BUTTON = -1,
};

/* Timing in fixed update ticks (30 Hz). */
enum {
    APP_GAME_HOLD_TICKS = 30,         /**< Hold this long in a game to return to the menu. */
    APP_GAME_HOLD_FEEDBACK_TICKS = 6, /**< Hold progress is shown after this. */
    APP_GAME_DEVICE_DELAY_TICKS = 14, /**< Device "thinks" before playing. */
    APP_GAME_OVER_LOCK_TICKS = 12,    /**< Taps ignored right after a round ends. */
};

typedef struct {
    uint16_t width;    /**< Viewport width in pixels, 1..65535. */
    uint16_t height;   /**< Viewport height in pixels, 1..65535. */
} app_game_config_t;

typedef struct {
    uint32_t tick;       /**< Update count, wraps modulo 2^32; not milliseconds. */
    int32_t pointer_x;   /**< Pixels from left edge, 0..width-1. */
    int32_t pointer_y;   /**< Pixels from top edge, 0..height-1. */
    bool pointer_down;
    bool paused;

    app_game_phase_t phase;
    app_game_mode_t mode;
    uint8_t board[APP_GAME_CELLS];        /**< app_game_mark_t per cell, row-major. */
    uint32_t placed_tick[APP_GAME_CELLS]; /**< Tick a mark was placed, for the draw-in. */
    app_game_mark_t turn;                 /**< Mark to play next while playing. */
    app_game_mark_t winner;               /**< NONE with phase OVER means a draw. */
    int8_t win_cells[APP_GAME_SIZE];      /**< Winning line, valid when winner != NONE. */
    uint16_t score_x;
    uint16_t score_o;
    uint16_t draws;
    int8_t pressed_cell;                  /**< Cell under a press, or APP_GAME_NO_CELL. */
    int8_t pressed_button;                /**< Menu button under a press, or APP_GAME_NO_BUTTON. */
    uint16_t hold_ticks;                  /**< Ticks the current press has lasted. */
    bool device_thinking;                 /**< One player mode, device to move. */
} app_game_snapshot_t;

/** Copy config and create a caller-owned model on the menu; arguments must be non-NULL.
 * Width/height must be positive; clears *out_handle on failure.
 * Returns APP_GAME_OK, APP_GAME_INVALID_ARGUMENT or APP_GAME_NO_MEMORY. */
app_game_err_t app_game_create(const app_game_config_t *config, app_game_handle_t *out_handle);

/** Free the model and clear the handle. NULL pointer/handle is a no-op. */
void app_game_destroy(app_game_handle_t *handle);

/** Return to the menu and clear scores, input and pause; keep viewport. NULL is a no-op. */
void app_game_reset(app_game_handle_t handle);
/** Change pause state. NULL is a no-op. Pausing stops ticks and ignores taps. */
void app_game_set_paused(app_game_handle_t handle, bool paused);
/** Set pointer coordinates in pixels (clamped to viewport) and button state.
 * A tap acts on release; holding in a game returns to the menu. NULL is a no-op. */
void app_game_set_pointer(app_game_handle_t handle, int32_t x, int32_t y, bool pressed);
/** Advance one fixed tick unless paused; the caller supplies cadence (30 Hz).
 * NULL handle is a no-op; no rendering or hardware access. */
void app_game_update(app_game_handle_t handle);
/** Return a value snapshot on the owning loop; NULL returns all zeros. */
app_game_snapshot_t app_game_read(app_game_handle_t handle);

/** Menu button rectangle for button 0 (1 player) or 1 (2 players). */
static inline int32_t app_game_button_top(int button)
{
    return APP_GAME_BUTTON_TOP + button * (APP_GAME_BUTTON_H + APP_GAME_BUTTON_GAP);
}

#ifdef __cplusplus
}
#endif
