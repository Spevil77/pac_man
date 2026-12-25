CC      = gcc
CFLAGS  = -O2 -Wall -Wextra -std=c11
SDLFLAGS = $(shell sdl2-config --cflags --libs 2>/dev/null)
WINDRES = windres

BUILD = build
CORE_SRC = core/maze.c core/bfs.c core/eval.c core/minimax.c core/pac_control.c core/GameRules.c

.PHONY: all game sim sim_minimax test clean

all: game sim sim_minimax test

# Compilation du jeu jouable; seule cible liée à SDL2.
game: $(BUILD)/game
$(BUILD)/game: game/main.c render/render.c render/input.c $(CORE_SRC) | $(BUILD)
	$(WINDRES) app.rc $(BUILD)/app.res
	$(CC) $(CFLAGS) $^ $(BUILD)/app.res -o $@ $(SDLFLAGS)

# Simulations comparant les stratégies, sans interface graphique ni SDL.
sim: $(BUILD)/sim
$(BUILD)/sim: sim/sim_main.c sim/sim_runner.c sim/sim_runner.h $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) sim/sim_main.c sim/sim_runner.c $(CORE_SRC) -o $@ -lm

sim_minimax: $(BUILD)/sim_minimax
$(BUILD)/sim_minimax: sim/sim_minimax_main.c sim/sim_runner.c sim/sim_runner.h $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) sim/sim_minimax_main.c sim/sim_runner.c $(CORE_SRC) -o $@ -lm

# Tests de régression, eux aussi sans SDL.
test: $(BUILD)/test $(BUILD)/test_movement $(BUILD)/test_turn_buffer $(BUILD)/test_bfs $(BUILD)/test_eval $(BUILD)/test_game_rules
	./$(BUILD)/test
	./$(BUILD)/test_movement
	./$(BUILD)/test_turn_buffer
	./$(BUILD)/test_bfs
	./$(BUILD)/test_eval
	./$(BUILD)/test_game_rules
$(BUILD)/test: tests/test_minimax.c $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@ -lm
$(BUILD)/test_movement: tests/test_movement.c $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@ -lm
$(BUILD)/test_turn_buffer: tests/test_turn_buffer.c $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@ -lm
$(BUILD)/test_bfs: tests/test_bfs.c $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@ -lm
$(BUILD)/test_eval: tests/test_eval.c $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@ -lm
$(BUILD)/test_game_rules: tests/test_game_rules.c $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@ -lm

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
