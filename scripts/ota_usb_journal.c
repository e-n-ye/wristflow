#include "ota_ab.h"
#include <stdio.h>
#include <string.h>

static bool read_exact(const char *path, uint8_t *data, size_t size)
{
    FILE *file = fopen(path, "rb");
    if (!file) return false;
    bool ok = fread(data, 1, size, file) == size && fgetc(file) == EOF && !ferror(file);
    return fclose(file) == 0 && ok;
}

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Also used by the fake NOR test. Never opens a device. */
int main(int argc, char **argv)
{
    uint8_t pair[16384], manifest[336], ready[WF_OTA_AB_BYTES];
    bool inspect = argc == 3 && !strcmp(argv[1], "--inspect-stable");
    if ((!inspect && argc != 5) || !read_exact(argv[inspect ? 2 : 1], pair, sizeof pair)) return 1;
    wf_ota_ab_state_t current, next;
    int selected = wf_ota_ab_select(&current, pair, WF_OTA_AB_BYTES, pair + 8192, WF_OTA_AB_BYTES);
    if (selected < 0 || current.phase != WF_OTA_AB_STABLE || current.generation > UINT32_MAX - 3) return 1;
    if (inspect) {
        /* A pair-only window is not a journal repair. Require both records and
         * the same erased padding written by the ordinary A/B installer. */
        wf_ota_ab_state_t unused;
        for (unsigned offset = 0; offset < sizeof pair; offset += 8192) {
            if (!wf_ota_ab_decode(&unused, pair + offset, WF_OTA_AB_BYTES)) return 1;
            for (unsigned i = WF_OTA_AB_BYTES; i < 8192; ++i)
                if (pair[offset + i] != 0xff) return 1;
        }
        return printf("%u %u %u\n", current.stable, (unsigned)selected, current.generation) < 0;
    }
    if (!read_exact(argv[2], manifest, sizeof manifest) || memcmp(manifest, "WFR1", 4)) return 1;
    wf_ota_ab_image_t candidate = {.bytes = le32(manifest + 40), .release = le32(manifest + 44)};
    memcpy(candidate.sha256, manifest + 48, 32);
    if (!wf_ota_ab_stage(&next, &current, &candidate) || !wf_ota_ab_encode(&next, ready)) return 1;
    unsigned other = 1u - (unsigned)selected;
    memcpy(pair + 8192 * other, ready, sizeof ready);
    wf_ota_ab_state_t loaded;
    if (wf_ota_ab_select(&loaded, pair, WF_OTA_AB_BYTES, pair + 8192, WF_OTA_AB_BYTES) != (int)other ||
        loaded.phase != WF_OTA_AB_READY || loaded.generation != next.generation) return 1;
    FILE *file = fopen(argv[3], "wb");
    if (!file) return 1;
    bool wrote = fwrite(ready, 1, sizeof ready, file) == sizeof ready;
    if (fclose(file) != 0 || !wrote) return 1;
    file = fopen(argv[4], "w");
    if (!file) return 1;
    wrote = fprintf(file, "%u %u %u\n", current.stable, other, current.generation) > 0;
    return fclose(file) == 0 && wrote ? 0 : 1;
}
