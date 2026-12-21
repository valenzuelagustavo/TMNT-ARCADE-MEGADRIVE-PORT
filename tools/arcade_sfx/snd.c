#include "game/assets.h"
#include "game/extract.h"
#include "tmnt/machine.h"
#include "tmnt/sound_board.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static void put16(FILE *f, unsigned v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }
static void put32(FILE *f, unsigned v) { put16(f, v & 0xFFFF); put16(f, v >> 16); }

int main(int argc, char **argv)
{
	if (argc < 6) { fprintf(stderr, "snd ROMZIP ASSETS CMD SECONDS OUT.wav [CMD2 AT_FRAME]\n"); return 1; }
	const char *rom = argv[1], *assets = argv[2];
	int cmd = (int)strtol(argv[3], NULL, 0);
	double seconds = atof(argv[4]);
	FILE *probe;
	char path[1024];
	snprintf(path, sizeof(path), "%s/version.txt", assets);
	if ((probe = fopen(path, "rb")) == NULL) {
		const char *p = game_assets_extract(rom, assets);
		if (p) { fprintf(stderr, "extract: %s\n", p); return 1; }
	} else fclose(probe);
	const char *p = assets_load(assets);
	if (p) { fprintf(stderr, "assets_load: %s\n", p); return 1; }
	tmnt_reset();
	p = tmnt_sound_init();
	if (p) { fprintf(stderr, "sound_init: %s\n", p); return 1; }
	tmnt_sound_attach();
	fprintf(stderr, "ready, cpu clock %u\n", (unsigned)TMNT_CPU_CLOCK);
	uint64_t per_frame = (uint64_t)TMNT_FRAME_CYCLES;
	int frames = (int)(seconds * 59.2);
	size_t cap = 1 << 22, n = 0;
	int16_t *buf = malloc(cap * sizeof(int16_t));
	uint32_t rate = 0;
	for (int f = 0; f < frames; f++) {
		if (f == 2) {
			/* the 68000 writes the command to the latch, then lowers 0A0001's bit 3 (the Z80's IRQ) */
			tmnt_write16(0x0A0008u, (uint16_t)cmd, 0x00FFu);
			tmnt_write16(0x0A0000u, 0x0008u, 0x00FFu);
			tmnt_write16(0x0A0000u, 0x0000u, 0x00FFu);
		}
		if (argc >= 8 && f == atoi(argv[7])) {
			tmnt_write16(0x0A0008u, (uint16_t)strtol(argv[6], NULL, 0), 0x00FFu);
			tmnt_write16(0x0A0000u, 0x0008u, 0x00FFu);
			tmnt_write16(0x0A0000u, 0x0000u, 0x00FFu);
		}
		tmnt_board.cycles += per_frame;
		tmnt_sound_end_frame(tmnt_board.cycles);
		size_t count = 0;
		const int16_t *s = tmnt_sound_mix(&count);
		rate = tmnt_sound_mix_rate();
		if (n + count > cap) { cap *= 2; buf = realloc(buf, cap * sizeof(int16_t)); }
		memcpy(buf + n, s, count * sizeof(int16_t));
		n += count;
	}
	fprintf(stderr, "samples %zu rate %u irqs %u\n", n, rate, (unsigned)tmnt_board.sound_irqs);
	FILE *o = fopen(argv[5], "wb");
	fwrite("RIFF", 1, 4, o); put32(o, 36 + (unsigned)(n * 2)); fwrite("WAVEfmt ", 1, 8, o);
	put32(o, 16); put16(o, 1); put16(o, 1); put32(o, rate); put32(o, rate * 2); put16(o, 2); put16(o, 16);
	fwrite("data", 1, 4, o); put32(o, (unsigned)(n * 2)); fwrite(buf, 2, n, o);
	fclose(o);
	return 0;
}
