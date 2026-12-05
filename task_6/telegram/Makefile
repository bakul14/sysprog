.PHONY: linux clean distclean

TARGET = telegram

ARGS = \
	-std=c23 \
	-O2 \
	-Wall \
	-Werror \
	-Wextra \
	-Wpedantic \
	-Wsign-conversion

CRYPTO_CFLAGS = $(shell pkg-config --cflags libcrypto)
CRYPTO_LIBS   = $(shell pkg-config --libs libcrypto)

SOURCES = \
	crypto/1_xor.c \
	crypto/2_aes.c \
	crypto/3_plain.c \
	crypto/cipher.c \
	transport/1_pipe.c \
	transport/2_fifo.c \
	transport/3_tcp.c \
	transport/4_udp.c \
	transport/5_icmp.c \
	transport/transport.c \
	chat.c \
	options.c \
	main.c

linux:
	bear -- cc $(ARGS) $(CRYPTO_CFLAGS) -c $(SOURCES)
	cc $(notdir $(SOURCES:.c=.o)) $(CRYPTO_LIBS) -o $(TARGET)

clean:
	rm -f $(TARGET) *.o

distclean: clean
	rm -f compile_commands.json
	rm -rf .cache
