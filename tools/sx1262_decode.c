/* Photographs of MISO and BUSY into 16-bit I/Q: sx1262_decode wide|narrow < photos > iq16 */
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "sx1262_narrow.h"
#include "sx1262_wide.h"

int main(int argc, char **argv)
{
    static sx_wide_t w;
    static sx_narrow_t n;
    static uint8_t in[SX_NARROW_BYTES * 256];
    static int16_t out[2 * 512];
    if (argc != 2 || (strcmp(argv[1], "wide") && strcmp(argv[1], "narrow"))) {
        fputs("usage: sx1262_decode wide|narrow < photos > iq16\n", stderr);
        return 2;
    }
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    const int wide = argv[1][0] == 'w';
    const size_t each = wide ? SX_WIDE_BYTES * SX_WIDE_DEC : SX_NARROW_BYTES;
    sx_wide_init(&w);
    sx_narrow_init(&n);
    for (size_t got; (got = fread(in, 1, sizeof in, stdin)) >= each;) {
        const unsigned pairs = (unsigned)(got / each);
        if (wide) sx_wide_block(&w, in, out, pairs); else sx_narrow_block(&n, in, out, pairs);
        if (fwrite(out, 4, pairs, stdout) != pairs) return 1;
    }
    return 0;
}
