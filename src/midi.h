/* MIDI byte parser and non-blocking port. */
#ifndef MIDI_H
#define MIDI_H
#include <asm/termbits.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
typedef struct { int fd; unsigned char status, data[2]; int n; } Midi;
/* Returns 1 when m->status and m->data hold a complete channel message. */
static inline int midi_parse(Midi *m, unsigned char b) {
    if (b >= 0xf8) return 0;                            /* clock and other real time */
    if (b >= 0x80) { m->status = b < 0xf0 ? b : 0; m->n = 0; return 0; }
    if (!m->status) return 0;                           /* inside SysEx */
    m->data[m->n++] = b;
    int need = (m->status & 0xe0) == 0xc0 ? 1 : 2;
    if (m->n < need) return 0;
    if (need == 1) m->data[1] = 0;
    m->n = 0; return 1;
}
static inline int midi_open_serial(const char *path) {
    int fd = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC); if (fd < 0) return -1;
    struct termios2 t; if (ioctl(fd, TCGETS2, &t) < 0) { close(fd); return -1; }
    t.c_iflag = 0; t.c_oflag = 0; t.c_lflag = 0; t.c_cflag = CS8 | CREAD | CLOCAL | BOTHER | (BOTHER << IBSHIFT);
    t.c_ispeed = t.c_ospeed = 31250; memset(t.c_cc, 0, sizeof t.c_cc);
    if (ioctl(fd, TCSETS2, &t) < 0 || ioctl(fd, TCGETS2, &t) < 0 || t.c_ospeed < 30900 || t.c_ospeed > 31600) { close(fd); return -1; }
    ioctl(fd, TCFLSH, TCIOFLUSH); return fd;
}
/* The USB gadget appears as an ALSA card whose id is "MIDI". */
static inline int midi_open_usb(void) {
    for (int c = 0; c < 8; c++) {
        char p[48], id[16] = ""; snprintf(p, sizeof p, "/proc/asound/card%d/id", c);
        FILE *f = fopen(p, "r"); if (!f) continue;
        if (!fgets(id, sizeof id, f)) id[0] = 0;
        fclose(f); if (strcmp(id, "MIDI\n")) continue;
        snprintf(p, sizeof p, "/dev/snd/midiC%dD0", c); return open(p, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    }
    return -1;
}
#endif
