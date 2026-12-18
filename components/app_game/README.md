# app_game

Owns the tic tac toe rules: menu, 1 or 2 player mode, rounds, scores, taps, the
hold-to-menu gesture and the device opponent, plus pause/reset and fixed ticks.
It is pure C with no Engine, RTOS, display or other application dependency.
The private instance is defined only in `app_game.c`; `include/app_game.h` exports
an opaque handle, configuration values and value snapshots.

```c
app_game_handle_t game = NULL;
const app_game_config_t config = {480, 480}; /* pixels */
if (app_game_create(&config, &game) == APP_GAME_OK) {
    app_game_set_pointer(game, 20, 30, true);
    app_game_update(game); /* one fixed tick, not elapsed milliseconds */
    app_game_snapshot_t snapshot = app_game_read(game);
    (void)snapshot;
    app_game_destroy(&game);
}
```

The creator owns the handle and serializes every call on one loop. Config is
copied, snapshots contain no owned pointers, destroy clears the owner handle.
Destroy before reusing an owned handle slot; callbacks must not retain freed handles.
Calls are synchronous, with no locks, waits or deadlines; only create/destroy use
the allocator. Other operations perform bounded in-memory work. Creation reports
invalid arguments or allocation failure; harmless NULL behavior for other
operations is documented in the public header. Ticks wrap modulo 2^32; viewport
coordinates are pixels and are clamped.

A tap acts on release at the cell where the press began; a hold of
`APP_GAME_HOLD_TICKS` in a game returns to the menu and cancels the tap.
The opponent's randomness is seeded and mixed with the tick, so replays are
deterministic.

Adapters translate input into these public calls. Rendering
reads snapshots and must not reach into the private struct. Test game rules with
a native C compiler without firmware or graphics dependencies.
