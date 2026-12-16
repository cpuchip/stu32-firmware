/* store_img (unit 112, abacus #24810, #24821): a state image as the board's abstate partition holds it, for a boot test.
 *
 *   build/store_img IMAGE OUT.bin
 *   build/store_img --get PART.bin OUT.img      (T395) the newest good image in a partition read off a board (abstate
 *                                               first: a read of abstate and abapps together is taken as abstate's
 *                                               0x80000 bytes), as the board's load finds it; none: exit 1
 *
 * IMAGE is a core image as SAVE writes it (tests/golden-*.img; any version: nothing here reads it, so an image an
 * older or newer build wrote goes in as it is). OUT.bin is a whole partition, 0x80000 bytes as the stand-in's
 * device/standin/partitions.csv gives abstate: erased (0xFF), then the image saved once through firmware/store.c, as
 * the board's own save writes it (sector 4096, slot half the partition). Checked here: the store's load, the board's
 * load path, gives the image back byte for byte. device/standin/run.sh's BOOT_IMAGE writes OUT.bin with esptool; the
 * next boot loads it, and prints "load: N bytes ok" or "load: image refused: MEMORY CLEAR". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "store.h"

#define PART_SIZE 0x80000u

static uint8_t part[PART_SIZE];

static int f_erase(void *x, uint32_t off, uint32_t len)
{
    (void)x;
    if (off > PART_SIZE || len > PART_SIZE - off) return -1;
    memset(part + off, 0xFF, len);
    return 0;
}

static int f_write(void *x, uint32_t off, const void *src, uint32_t len)
{
    (void)x;
    if (off > PART_SIZE || len > PART_SIZE - off) return -1;
    memcpy(part + off, src, len);
    return 0;
}

static int f_read(void *x, uint32_t off, void *dst, uint32_t len)
{
    (void)x;
    if (off > PART_SIZE || len > PART_SIZE - off) return -1;
    memcpy(dst, part + off, len);
    return 0;
}

/* T395: a board's saved image out of its abstate, for the host to read before the board is written */
static int get(const char *in, const char *out)
{
    static uint8_t img[PART_SIZE / 2];
    FILE *f = fopen(in, "rb");
    if (!f) {
        fprintf(stderr, "store_img: %s: can't open\n", in);
        return 2;
    }
    memset(part, 0xFF, sizeof part);
    size_t n = fread(part, 1, sizeof part, f);
    fclose(f);
    if (n != PART_SIZE) {
        fprintf(stderr, "store_img: %s: %zu bytes, not abstate's %u\n", in, n, (unsigned)PART_SIZE);
        return 2;
    }
    ab_flash fl = {NULL, 4096, PART_SIZE / 2, f_erase, f_write, f_read, NULL};
    uint32_t got = ab_store_load(&fl, img, sizeof img);
    if (!got) {
        printf("store_img: %s: no good image (the board would say \"load: no image\")\n", in);
        return 1;
    }
    f = fopen(out, "wb");
    if (!f || fwrite(img, 1, got, f) != got || fclose(f)) {
        fprintf(stderr, "store_img: %s: can't write\n", out);
        return 1;
    }
    printf("store_img: %s: the newest good image, %u bytes (its header's version %u), sequence %u, in %s\n", in,
           (unsigned)got, got >= 6 ? (unsigned)(img[4] | img[5] << 8) : 0u, (unsigned)ab_store_seq(&fl), out);
    return 0;
}

int main(int argc, char **argv)
{
    static uint8_t img[PART_SIZE / 2], back[PART_SIZE / 2];
    if (argc == 4 && !strcmp(argv[1], "--get")) return get(argv[2], argv[3]);
    if (argc != 3) {
        fprintf(stderr, "usage: store_img IMAGE OUT.bin\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        fprintf(stderr, "store_img: %s: can't open\n", argv[1]);
        return 2;
    }
    size_t n = fread(img, 1, sizeof img, f);
    int more = fgetc(f) != EOF;
    fclose(f);
    if (n == 0 || more || n > PART_SIZE / 2 - AB_STORE_HEADER) {
        fprintf(stderr, "store_img: %s: %zu bytes; an image is 1 to %u\n", argv[1], n,
                (unsigned)(PART_SIZE / 2 - AB_STORE_HEADER));
        return 2;
    }
    if (n < 16 || memcmp(img, "ABSI", 4) != 0) {     /* (not read past its magic: but junk never reaches a board) */
        fprintf(stderr, "store_img: %s: not a state image (no ABSI)\n", argv[1]);
        return 2;
    }
    memset(part, 0xFF, sizeof part);
    ab_flash fl = {NULL, 4096, PART_SIZE / 2, f_erase, f_write, f_read, NULL};
    if (ab_store_save(&fl, img, (uint32_t)n) != 0) {
        fprintf(stderr, "store_img: the store's save failed\n");
        return 1;
    }
    uint32_t got = ab_store_load(&fl, back, sizeof back);
    if (got != n || memcmp(back, img, n) != 0) {
        fprintf(stderr, "store_img: the store's load gave %u bytes, not the image's %zu\n", (unsigned)got, n);
        return 1;
    }
    f = fopen(argv[2], "wb");
    if (!f || fwrite(part, 1, sizeof part, f) != sizeof part || fclose(f)) {
        fprintf(stderr, "store_img: %s: can't write\n", argv[2]);
        return 1;
    }
    printf("store_img: %s, %zu bytes (its header's version %u, the least its content needs), as the store saves it, sequence %u, in %s (%u bytes); the store's load "
           "gives it back whole\n", argv[1], n, (unsigned)(img[4] | img[5] << 8), (unsigned)ab_store_seq(&fl),
           argv[2], (unsigned)PART_SIZE);
    return 0;
}
