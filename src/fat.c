#include "benjie.h"

static uint16_t rd16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void str_copy(char *dst, const char *src, int max_len) {
    int i = 0;
    while (src[i] && i < max_len - 1) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

int bj_fat_mount(bj_fat_t *vol) {
    vol->mounted = 0;
    vol->cached_fat_sec = 0xffffffffu;
    if (bj_sd_init() != 0) return -1;

    bj_sd_read_lba(0u, BJ_SD_SEC_BUF);
    uint32_t part_lba = 0;
    if (BJ_SD_SEC_BUF[510] == 0x55 && BJ_SD_SEC_BUF[511] == 0xaa &&
        BJ_SD_SEC_BUF[0] != 0xeb && BJ_SD_SEC_BUF[0] != 0xe9) {
        part_lba = rd32(BJ_SD_SEC_BUF + 446 + 8);
        bj_sd_read_lba(part_lba, BJ_SD_SEC_BUF);
    }
    if (BJ_SD_SEC_BUF[510] != 0x55 || BJ_SD_SEC_BUF[511] != 0xaa) return -2;
    if (rd16(BJ_SD_SEC_BUF + 11) != 512) return -3;

    vol->spc = BJ_SD_SEC_BUF[13];
    uint16_t rsvd     = rd16(BJ_SD_SEC_BUF + 14);
    uint8_t  nfats    = BJ_SD_SEC_BUF[16];
    uint16_t root_ent = rd16(BJ_SD_SEC_BUF + 17);
    uint16_t fat_sz16 = rd16(BJ_SD_SEC_BUF + 22);
    uint32_t fat_sz   = fat_sz16 ? fat_sz16 : rd32(BJ_SD_SEC_BUF + 36);

    vol->is_fat32      = fat_sz16 ? 0u : 1u;
    vol->fat_lba       = part_lba + rsvd;
    vol->root_dir_lba  = vol->fat_lba + (uint32_t)nfats * fat_sz;
    vol->root_dir_secs = ((uint32_t)root_ent * 32u + 511u) / 512u;
    vol->data_lba      = vol->root_dir_lba + vol->root_dir_secs;
    vol->root_clus     = vol->is_fat32 ? rd32(BJ_SD_SEC_BUF + 44) : 0u;
    vol->mounted       = 1;
    return 0;
}

uint32_t bj_fat_next_clus(bj_fat_t *vol, uint32_t clus) {
    uint32_t off = vol->is_fat32 ? (clus * 4u) : (clus * 2u);
    uint32_t sec = vol->fat_lba + (off >> 9);
    uint32_t idx = off & 511u;
    if (sec != vol->cached_fat_sec) {
        bj_sd_read_lba(sec, BJ_FAT_SEC_BUF);
        vol->cached_fat_sec = sec;
    }
    if (vol->is_fat32) {
        uint32_t nxt = rd32(BJ_FAT_SEC_BUF + idx) & 0x0fffffffu;
        return (nxt >= 0x0ffffff8u) ? 0u : nxt;
    }
    uint32_t nxt = rd16(BJ_FAT_SEC_BUF + idx);
    return (nxt >= 0xfff8u) ? 0u : nxt;
}

static void copy_lfn(char *lfn, int seq, const uint8_t *ent) {
    static const uint8_t offs[13] = {1,3,5,7,9,14,16,18,20,22,24,28,30};
    int base = (seq - 1) * 13;
    for (int i = 0; i < 13; i++) {
        int pos = base + i;
        if (pos >= BJ_FAT_NAME_MAX - 1) break;
        uint16_t ch = rd16(ent + offs[i]);
        if (ch == 0 || ch == 0xffff) { lfn[pos] = 0; break; }
        lfn[pos] = (ch < 128u) ? (char)ch : '?';
    }
}

static void fmt_83(char *dst, const uint8_t *ent) {
    int n = 0;
    for (int i = 0; i < 8 && ent[i] != ' '; i++)
        if (n < BJ_FAT_NAME_MAX - 1) dst[n++] = (char)ent[i];
    if (ent[8] != ' ') {
        if (n < BJ_FAT_NAME_MAX - 1) dst[n++] = '.';
        for (int i = 8; i < 11 && ent[i] != ' '; i++)
            if (n < BJ_FAT_NAME_MAX - 1) dst[n++] = (char)ent[i];
    }
    dst[n] = 0;
}

static int parse_dir_sec(const bj_fat_t *vol, const uint8_t *sec, char *lfn, int *has_lfn,
                         bj_dirent_t *out, int *count, int max_items) {
    for (int e = 0; e < 16; e++) {
        const uint8_t *ent = sec + e * 32;
        if (ent[0] == 0x00) return 1;
        if (ent[0] == 0xe5) { *has_lfn = 0; continue; }
        uint8_t attr = ent[11];
        if (attr == 0x0f) {
            int seq = ent[0] & 0x1f;
            if (ent[0] & 0x40) {
                for (int k = 0; k < BJ_FAT_NAME_MAX; k++) lfn[k] = 0;
                *has_lfn = 1;
            }
            if (seq >= 1 && seq <= 3) copy_lfn(lfn, seq, ent);
            continue;
        }
        if (attr & 0x08) { *has_lfn = 0; continue; }
        if (ent[0] == '.' && (ent[1] == ' ' || ent[1] == '.')) { *has_lfn = 0; continue; }
        if (*count < max_items) {
            bj_dirent_t *it = &out[(*count)++];
            if (*has_lfn && lfn[0]) str_copy(it->name, lfn, BJ_FAT_NAME_MAX);
            else fmt_83(it->name, ent);
            it->is_dir = (attr & 0x10) ? 1u : 0u;
            it->size = rd32(ent + 28);
            uint32_t hi = vol->is_fat32 ? ((uint32_t)rd16(ent + 20) << 16) : 0u;
            it->first_clus = hi | (uint32_t)rd16(ent + 26);
        }
        *has_lfn = 0;
    }
    return 0;
}

int bj_fat_list_dir(bj_fat_t *vol, uint32_t clus, bj_dirent_t *out, int max_items) {
    int count = 0;
    if (!vol->mounted) return -1;
    char lfn[BJ_FAT_NAME_MAX];
    int has_lfn = 0;
    for (int k = 0; k < BJ_FAT_NAME_MAX; k++) lfn[k] = 0;

    if (clus == 0 && !vol->is_fat32) {
        for (uint32_t s = 0; s < vol->root_dir_secs && count < max_items; s++) {
            bj_sd_read_lba(vol->root_dir_lba + s, BJ_SD_SEC_BUF);
            if (parse_dir_sec(vol, BJ_SD_SEC_BUF, lfn, &has_lfn, out, &count, max_items)) break;
        }
        return count;
    }
    if (clus == 0 && vol->is_fat32) clus = vol->root_clus;
    int guard = 0;
    while (clus >= 2 && count < max_items && guard < 16) {
        uint32_t lba = vol->data_lba + (clus - 2u) * (uint32_t)vol->spc;
        for (uint32_t s = 0; s < vol->spc && count < max_items; s++) {
            bj_sd_read_lba(lba + s, BJ_SD_SEC_BUF);
            if (parse_dir_sec(vol, BJ_SD_SEC_BUF, lfn, &has_lfn, out, &count, max_items)) return count;
        }
        clus = bj_fat_next_clus(vol, clus);
        guard++;
    }
    return count;
}
