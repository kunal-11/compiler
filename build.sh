clang -std=c11 -pedantic-errors \
	-g -gdwarf-4 \
    -Wall -Wextra -Wno-unused-function -Wconversion -Wshadow -Wimplicit-fallthrough \
	-fsanitize=address,undefined -fno-strict-aliasing \
	-DBUILD_DEBUG \
	src/platform_linux.c \
    -o out/compiler
