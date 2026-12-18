// SPDX-License-Identifier: Apache-2.0
#pragma once
/* Draws one frame from a model snapshot. Call between BeginDrawing/EndDrawing. */
#include "../../app_game/include/app_game.h"

void game_view_draw(const app_game_snapshot_t *state);
