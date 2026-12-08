CC = gcc
ORACLE_HOME ?= /opt/oracle/instantclient_21_15
PROC = $(ORACLE_HOME)/sdk/proc
ORACLE_INC = $(ORACLE_HOME)/sdk/include
ORACLE_LIB = $(ORACLE_HOME)

SRC_DIR = src
BUILD_DIR = build

PROCFLAGS = -fcommon threads=yes hold_cursor=yes varchar=yes parse=partial code=ansi_c \
            maxopencursors=30 define=LINUX \
            include=$(SRC_DIR) include=$(ORACLE_INC) \
            sys_include=/usr/lib/gcc/x86_64-linux-gnu/13/include sys_include=/usr/include sys_include=/usr/include/x86_64-linux-gnu

CFLAGS = -g -fcommon -Wall -fPIC -pthread -O2 -I$(SRC_DIR) -I$(ORACLE_INC)
LDFLAGS = -shared -pthread -L$(ORACLE_LIB) -lclntsh

TARGET = $(BUILD_DIR)/libnoyau.so
OBJS = $(BUILD_DIR)/noyau_comm.o $(BUILD_DIR)/noyau_proc.o $(BUILD_DIR)/noyau_util.o

all: $(TARGET)

$(BUILD_DIR)/noyau_proc.c: $(SRC_DIR)/noyau_proc.pc
	@mkdir -p $(BUILD_DIR)
	$(PROC) $(PROCFLAGS) iname=$< oname=$@

$(BUILD_DIR)/%.o: $(BUILD_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CC) -shared -pthread $^ -L$(ORACLE_LIB) -lclntsh -lm -o $@
	@echo "[SUCCES] $(TARGET) genere !"

clean:
	rm -rf $(BUILD_DIR)

TEST_BIN = $(BUILD_DIR)/test_dso

$(TEST_BIN): tests/test_dso.c $(TARGET)
	$(CC) -g -fcommon -Wall -O2 -I$(SRC_DIR) -I$(ORACLE_INC) $< -L$(BUILD_DIR) -lnoyau -L$(ORACLE_LIB) -lclntsh -lm -Wl,-rpath,'$$ORIGIN' -o $@

test: $(TEST_BIN)
	TNS_ADMIN=$(PWD)/tns $(TEST_BIN) "/user=dso_test/passwd=DsoTest123/base=FREEPDB1/module=BENCH/app=TEST/date=08-12-2026:09.00/source=ORACLE/heure=2359/delai=1/oramod=1/trace=1"
