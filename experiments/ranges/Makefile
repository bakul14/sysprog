.PHONY: linux clean distclean

TARGET = range

ARGS = \
	-std=c++23 \
	-O2 \
	-Wall \
	-Werror \
	-Wextra \
	-Wpedantic \
	-Wsign-conversion

SOURCES = \
	main.cpp

linux:
	bear -- c++ $(ARGS) -c $(SOURCES)
	c++ $(notdir $(SOURCES:.cpp=.o)) -o $(TARGET)

clean:
	rm -f range *.o

distclean: clean
	rm -f compile_commands.json
	rm -rf .cache
