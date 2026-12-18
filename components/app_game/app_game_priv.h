// SPDX-License-Identifier: Apache-2.0
#pragma once
/* Private helpers shared by the model and the device opponent. */
#include <stdbool.h>
#include <stdint.h>
#include "include/app_game.h"

enum { APP_GAME_LINE_COUNT = 8 };

/** Rows, columns and diagonals as cell indexes. */
extern const int8_t app_game_lines[APP_GAME_LINE_COUNT][APP_GAME_SIZE];

/** Return the mark owning a complete line, or NONE. Copies the line to
 * out_line when it is non-NULL and a winner exists. */
app_game_mark_t app_game_rules_winner(const uint8_t board[APP_GAME_CELLS], int8_t out_line[APP_GAME_SIZE]);

/** True when no empty cell remains. */
bool app_game_rules_full(const uint8_t board[APP_GAME_CELLS]);

/** Advance the xorshift32 state (never zero) and return the new value. */
uint32_t app_game_random(uint32_t *state);

/** Choose a cell for `me`: win, else block, else centre, else a corner or a
 * random cell now and then so the player can win. Returns APP_GAME_NO_CELL on
 * a full board. Deterministic for a given random state. */
int app_game_ai_choose(const uint8_t board[APP_GAME_CELLS], app_game_mark_t me, uint32_t *random_state);
