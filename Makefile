CC      = gcc
CFLAGS  = -O2 -Wall -Wextra -std=c11
SDLFLAGS = $(shell sdl2-config --cflags --libs 2>/dev/null)

BUILD = build
CORE_SRC = core/maze.c core/bfs.c core/eval.c core/minimax.c core/pac_control.c core/GameRules.c

.PHONY: all game sim sim_minimax test clean

all: game sim sim_minimax test

# Human-playable build -- the only target that links SDL2.
game: $(BUILD)/game
$(BUILD)/game: game/main.c render/render.c render/input.c $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@ $(SDLFLAGS)

# Headless strategy comparison simulations -- no SDL.
sim: $(BUILD)/sim
$(BUILD)/sim: sim/sim_main.c sim/sim_runner.c sim/sim_runner.h $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) sim/sim_main.c sim/sim_runner.c $(CORE_SRC) -o $@ -lm

sim_minimax: $(BUILD)/sim_minimax
$(BUILD)/sim_minimax: sim/sim_minimax_main.c sim/sim_runner.c sim/sim_runner.h $(CORE_SRC) | $(BUILD)
	$(CC) $(CFLAGS) sim/sim_minimax_main.c sim/sim_runner.c $(CORE_SRC) -o $@ -lm

# Regression tests -- also no SDL.
test: $(BUILD)/test $(BUILD)/test_movement $(BUILD)/test_turn_buffer $(BUILD)/test_bfs $(BUILD)/test_eval
	./$(BUILD)/test
	./$(BUILD)/test_movement
	./$(BUILD)/test_turn_buffer
	./$(BUILD)/test_bfs
	./$(BUILD)/test_eval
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

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
