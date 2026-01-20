CC = gcc
CFLAGS = -Wall -g

# Main test target
MAIN_TEST = test_assign1
MAIN_SRCS = storage_mgr.c dberror.c test_assign1_1.c
MAIN_OBJS = $(MAIN_SRCS:.c=.o)

# Error handling test target
ERROR_TEST = test_error_handling
ERROR_SRCS = storage_mgr.c dberror.c test_error_handling.c
ERROR_OBJS = $(ERROR_SRCS:.c=.o)

# Repeated open/close test target
REPEATED_OPEN_CLOSE_TEST = test_repeated_open_close
REPEATED_SRCS = storage_mgr.c dberror.c test_repeated_open_close.c
REPEATED_OBJS = $(REPEATED_SRCS:.c=.o)

all: $(MAIN_TEST) error_test repeated_open_close_test

$(MAIN_TEST): $(MAIN_OBJS)
	$(CC) $(CFLAGS) -o $(MAIN_TEST) $(MAIN_OBJS)

error_test: $(ERROR_OBJS)
	$(CC) $(CFLAGS) -o $(ERROR_TEST) $(ERROR_OBJS)

repeated_open_close_test: $(REPEATED_OBJS)
	$(CC) $(CFLAGS) -o $(REPEATED_OPEN_CLOSE_TEST) $(REPEATED_OBJS)

clean:
	rm -f $(MAIN_TEST) $(ERROR_TEST) $(REPEATED_OPEN_CLOSE_TEST) *.o

