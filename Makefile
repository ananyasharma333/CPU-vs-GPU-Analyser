CC = gcc
CFLAGS = -Wall -Wextra -O2

# Make sure directories exist (Linux/MSYS environment)
$(shell mkdir -p build results)

# Default target
all: build/analyzer

# 1. Preprocess main.c -> main.i
build/main.i: main.c timer.h reporter.h
	@echo "============================================================"
	@echo "[Step 1] Preprocessing main.c -> build/main.i"
	@echo "         Command: $$(CC) $$(CFLAGS) -E main.c -o build/main.i"
	@echo "============================================================"
	$(CC) $(CFLAGS) -E main.c -o build/main.i

# 2. Compile to assembly main.i -> main.s
build/main.s: build/main.i
	@echo "============================================================"
	@echo "[Step 2] Compiling main.i -> build/main.s"
	@echo "         Command: $$(CC) $$(CFLAGS) -S build/main.i -o build/main.s"
	@echo "============================================================"
	$(CC) $(CFLAGS) -S build/main.i -o build/main.s

# 3. Assemble to object file main.s -> main.o
build/main.o: build/main.s
	@echo "============================================================"
	@echo "[Step 3] Assembling main.s -> build/main.o"
	@echo "         Command: $$(CC) $$(CFLAGS) -c build/main.s -o build/main.o"
	@echo "============================================================"
	$(CC) $(CFLAGS) -c build/main.s -o build/main.o

# Normal compilation for utilities
build/timer.o: timer.c timer.h
	@echo "Compiling timer.c..."
	$(CC) $(CFLAGS) -c timer.c -o build/timer.o

build/reporter.o: reporter.c reporter.h
	@echo "Compiling reporter.c..."
	$(CC) $(CFLAGS) -c reporter.c -o build/reporter.o

build/history.o: history.c history.h
	@echo "Compiling history.c..."
	$(CC) $(CFLAGS) -c history.c -o build/history.o

build/profiler.o: profiler.c profiler.h
	@echo "Compiling profiler.c..."
	$(CC) $(CFLAGS) -c profiler.c -o build/profiler.o

# 4. Link everything together -> analyzer
build/analyzer: build/main.o build/timer.o build/reporter.o build/history.o build/profiler.o
	@echo "============================================================"
	@echo "[Step 4] Linking object files -> build/analyzer"
	@echo "         Command: $$(CC) $$(CFLAGS) build/main.o build/timer.o build/reporter.o build/history.o build/profiler.o -o build/analyzer -ldl"
	@echo "============================================================"
	$(CC) $(CFLAGS) build/main.o build/timer.o build/reporter.o build/history.o build/profiler.o -o build/analyzer -ldl
	@echo "Build successful! Run with ./build/analyzer"

clean:
	rm -rf build/* results/*

.PHONY: all clean
