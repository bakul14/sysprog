.PHONY: linux clean distclean

CXX = g++-16

TARGET = range

ARGS = \
	-std=c++23 \
	-O2 \
	-Wall \
	-Werror \
	-Wextra \
	-Wpedantic \
	-Wsign-conversion \
	-Wno-psabi

SOURCES = \
	main.cpp

linux:
	bear -- $(CXX) $(ARGS) -c $(SOURCES)
	$(CXX) $(notdir $(SOURCES:.cpp=.o)) -o $(TARGET)

clean:
	rm -f range *.o

distclean: clean
	rm -f compile_commands.json
	rm -rf .cache
