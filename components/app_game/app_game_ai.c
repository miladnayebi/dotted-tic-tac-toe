// SPDX-License-Identifier: Apache-2.0
/* Device opponent: strong on immediate threats, beatable with a fork. */
#include "app_game_priv.h"

enum {
    CENTRE = 4,
    AI_RANDOM_ONE_IN = 4,  /**< Plays a random free cell about one move in four. */
};

static const int8_t s_corners[] = {0, 2, 6, 8};

const int8_t app_game_lines[APP_GAME_LINE_COUNT][APP_GAME_SIZE] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
    {0, 4, 8}, {2, 4, 6},
};

app_game_mark_t app_game_rules_winner(const uint8_t board[APP_GAME_CELLS], int8_t out_line[APP_GAME_SIZE])
{
    for (int i = 0; i < APP_GAME_LINE_COUNT; ++i) {
        const int8_t *line = app_game_lines[i];
        const uint8_t mark = board[line[0]];
        if (mark != APP_GAME_MARK_NONE && board[line[1]] == mark && board[line[2]] == mark) {
            if (out_line) {
                for (int k = 0; k < APP_GAME_SIZE; ++k) {
                    out_line[k] = line[k];
                }
            }
            return (app_game_mark_t)mark;
        }
    }
    return APP_GAME_MARK_NONE;
}

bool app_game_rules_full(const uint8_t board[APP_GAME_CELLS])
{
    for (int i = 0; i < APP_GAME_CELLS; ++i) {
        if (board[i] == APP_GAME_MARK_NONE) {
            return false;
        }
    }
    return true;
}

uint32_t app_game_random(uint32_t *state)
{
    uint32_t x = *state ? *state : 0x9E3779B9U;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* Cell that completes a line of `mark`, or APP_GAME_NO_CELL. */
static int completing_cell(const uint8_t board[APP_GAME_CELLS], app_game_mark_t mark)
{
    for (int i = 0; i < APP_GAME_LINE_COUNT; ++i) {
        int own = 0;
        int empty = APP_GAME_NO_CELL;
        for (int k = 0; k < APP_GAME_SIZE; ++k) {
            const int cell = app_game_lines[i][k];
            if (board[cell] == mark) {
                ++own;
            } else if (board[cell] == APP_GAME_MARK_NONE) {
                empty = cell;
            }
        }
        if (own == APP_GAME_SIZE - 1 && empty != APP_GAME_NO_CELL) {
            return empty;
        }
    }
    return APP_GAME_NO_CELL;
}

/* Pick uniformly among the empty cells listed in `cells`. */
static int random_empty(const uint8_t board[APP_GAME_CELLS], const int8_t *cells, int count, uint32_t *random_state)
{
    int8_t free_cells[APP_GAME_CELLS];
    int free_count = 0;
    for (int i = 0; i < count; ++i) {
        if (board[cells[i]] == APP_GAME_MARK_NONE) {
            free_cells[free_count++] = cells[i];
        }
    }
    if (!free_count) {
        return APP_GAME_NO_CELL;
    }
    return free_cells[app_game_random(random_state) % (uint32_t)free_count];
}

int app_game_ai_choose(const uint8_t board[APP_GAME_CELLS], app_game_mark_t me, uint32_t *random_state)
{
    static const int8_t all_cells[APP_GAME_CELLS] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    const app_game_mark_t other = me == APP_GAME_MARK_X ? APP_GAME_MARK_O : APP_GAME_MARK_X;

    int cell = completing_cell(board, me);
    if (cell == APP_GAME_NO_CELL) {
        cell = completing_cell(board, other);
    }
    if (cell != APP_GAME_NO_CELL) {
        return cell;
    }
    if (app_game_random(random_state) % AI_RANDOM_ONE_IN == 0) {
        return random_empty(board, all_cells, APP_GAME_CELLS, random_state);
    }
    if (board[CENTRE] == APP_GAME_MARK_NONE) {
        return CENTRE;
    }
    cell = random_empty(board, s_corners, (int)sizeof(s_corners), random_state);
    return cell != APP_GAME_NO_CELL ? cell : random_empty(board, all_cells, APP_GAME_CELLS, random_state);
}
