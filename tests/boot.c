#include "music.h"
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
#include <assert.h>
Studio ui;
Track tracks[LIMIT];
int main(void) {

#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    ui.screen = START;
    for (int t = 0; t < 2400; t += 40) {
        ui.ms = t;
        for (int y = 0; y < 135; y += 27) {
            uint16_t line[6482];
            line[0] = line[6481] = 0xaffe;
            paint(&ui, y, line + 1);
            assert(line[0] == 0xaffe && line[6481] == 0xaffe);
            fwrite(line + 1, 2, 6480, stdout);
        }
    }
}
