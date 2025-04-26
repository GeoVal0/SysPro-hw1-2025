SRC_DIR := programs
BIN_DIR := bin
COMMON_SRC := programs/sync_store.c programs/logger.c programs/list.c programs/queue.c
CFLAGS := -Wall -Iinclude

CONSOLE := $(BIN_DIR)/fss_console
MANAGER := $(BIN_DIR)/fss_manager
WORKER := $(BIN_DIR)/worker

all: $(MANAGER) $(CONSOLE) $(WORKER)

$(CONSOLE): $(SRC_DIR)/fss_console.c
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $<

$(MANAGER): $(SRC_DIR)/fss_manager.c $(COMMON_SRC)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

$(WORKER): $(SRC_DIR)/worker.c
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -rf $(BIN_DIR)/*


run_manager: $(MANAGER)
	$(MANAGER) -l manager.log -c config.txt -n 3

run_console: $(CONSOLE)
	$(CONSOLE) -l console.log
