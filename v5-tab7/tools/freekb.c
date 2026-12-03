/* Tiny static ARM helper: prints available free KiB of argv[1] (default "/tmp") to stdout.
 * Replaces BusyBox df/awk (missing on ILCE-6400 BusyBox v1.13.4) for nflasha10 flash shield.
 */
#include <stdint.h>
#include <sys/statvfs.h>
#include <unistd.h>

static void write_u64(uint64_t v) {
    char buf[24];
    int i = 23;
    buf[i] = '\n';
    if (v == 0) {
        buf[--i] = '0';
    } else {
        while (v > 0 && i > 0) {
            buf[--i] = (char)('0' + (v % 10u));
            v /= 10u;
        }
    }
    (void)write(1, buf + i, (size_t)(24 - i));
}

int main(int argc, char **argv) {
    const char *path = (argc > 1 && argv[1][0]) ? argv[1] : "/tmp";
    struct statvfs st;
    if (statvfs(path, &st) != 0) return 1;
    uint64_t bsz = st.f_frsize ? (uint64_t)st.f_frsize : (uint64_t)st.f_bsize;
    uint64_t free_kb = ((uint64_t)st.f_bavail * bsz) / 1024u;
    write_u64(free_kb);
    return 0;
}
