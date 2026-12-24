/*
 * CD reads: VS's second copy of the request ring callbacks (a 4-entry ring),
 * BCD and CD position helpers, the sector checksum test, the sector reader,
 * the file-extent and archive-member readers and load_file. Uses
 * CD_STEP_SEEK..CD_STEP_DONE from <game/cd/cd_requests.h>.
 * VS.EXE object vs.cd_read.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBETC.H>
#include <LIBCD.H>
#include <game/cd/cd.h>
#include <game/cd/cd_requests.h>
#include <versus/core/data.h>
#include <game/ui/loading_screen.h>
#include <versus/cd/cd.h>

/*
 * CdReadyCallback of a read: copies each sector's data into the request.
 * Unlike ST.EXE's copy it ends a read with CdlNop polling, not by calling
 * the sync callback.
 */
ADDRESS(0x8002e720, 0x148)
void cd_request_ready_callback(u_char status, u_char *result) {
    StCdRequest *request = vs_cd_state.current;
    u_char param[8]; /* unused */
    u_long rest[70];

    (void)result;
    if (status == CdlDataReady) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            while (CdGetSector(request->read_cursor, 3) == 0)
                ;

            while (CdGetSector(request->read_cursor, 512) == 0)
                ;

            request->read_cursor += CD_SECTOR_SIZE;
            while (CdGetSector(rest, 70) == 0)
                ;

            if (--request->sectors_left == 0) {
                CdReadyCallback(0);
                request->step = CD_STEP_DONE;
                while (CdControlF(CdlNop, 0) == 0)
                    ;
            }

            break;
        }
    } else if (status == CdlDiskError) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            request->sectors_left = -1;
            CdReadyCallback(0);
            request->step = CD_STEP_DONE;
            while (CdControlF(CdlNop, 0) == 0)
                ;

            break;
        }
    }
}

/* CdSyncCallback of the request ring: seek, read, check, finish. */
ADDRESS(0x8002e868, 0x22c)
void cd_request_sync_callback(u_char status, u_char *result) {
    StCdRequest *request = vs_cd_state.current;

    (void)result;
    if (status == CdlComplete) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            switch (request->step) {
            case CD_STEP_SEEK:
                request->read_loc = request->loc;
                request->step = CD_STEP_READ;
                request->sectors_left = request->sectors;
                request->read_cursor = request->dest;
                CdReadyCallback(cd_request_ready_callback);
                CdSyncCallback(cd_request_sync_callback);
                while (CdControlF(CdlReadN, 0) == 0)
                    ;

                break;
            case CD_STEP_READ:
                break;
            case CD_STEP_DONE:
                if (request->kind == CD_REQUEST_READ) {
                    if (request->sectors_left != 0) {
                        request->step = CD_STEP_SEEK;
                        while (CdControl(CdlSeekL, (u_char *)&request->loc, 0) == 0)
                            ;
                    } else if (cd_checksum_mismatch(request->dest, request->sectors) != 0) {
                        request->step = CD_STEP_SEEK;
                        while (CdControl(CdlSeekL, (u_char *)&request->loc, 0) == 0)
                            ;
                    } else {
                        if (request->done != NULL) {
                            ((void (*)(u8 *))request->done)(request->dest);
                        }

                        cd_request_retire(request);
                    }
                } else if (request->done != NULL) {
                    ((void (*)(StCdRequest *))request->done)(request);
                }

                break;
            }

            break;
        }
    } else if (status == CdlAcknowledge) {
        /* Reads the volatile state (retail keeps the load) and acts on no value. */
        switch (request->kind) {}
    } else if (status == CdlDiskError) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            request->step = CD_STEP_SEEK;
            while (CdControl(CdlSeekL, (u_char *)&request->loc, 0) == 0)
                ;

            break;
        }
    }
}

/* Retires a request and starts the next one in the ring, or pauses. */
ADDRESS(0x8002ea94, 0xac)
void cd_request_retire(StCdRequest *request) {
    request->kind = CD_REQUEST_NONE;
    request->step = CD_STEP_SEEK;
    if (++request == &vs_cd_state.requests[VS_CD_REQUESTS]) {
        request -= VS_CD_REQUESTS;
    }

    vs_cd_state.current = request;
    if (request->kind != CD_REQUEST_NONE) {
        CdReadyCallback(0);
        CdSyncCallback(cd_request_sync_callback);
        while (CdControl(CdlSeekL, (u_char *)&request->loc, 0) == 0)
            ;
    } else {
        CdReadyCallback(0);
        CdSyncCallback(0);
        CdControl(CdlPause, 0, 0);
    }
}

ADDRESS(0x8002eb40, 0x20)
int bcd_to_int(u8 bcd) {
    return (bcd >> 4) * 10 + (bcd & 0xf);
}

ADDRESS(0x8002eb60, 0x3c)
int int_to_bcd(u8 value) {
    return ((value / 10) << 4) | (value % 10);
}

/* Sector number of a CD position (no 150-sector lead-in offset). */
ADDRESS(0x8002eb9c, 0x84)
u32 cd_loc_to_sector(CdlLOC *pos) {
    int minute = bcd_to_int(pos->minute);
    int second = bcd_to_int(pos->second);

    return minute * 60 * 75 + second * 75 + bcd_to_int(pos->sector);
}

/*
 * Writes a sector number as a BCD CD position. The stores go through a
 * volatile view: retail keeps the second-field store out of the last
 * call's delay slot (the ST.EXE twin cd_sector_to_loc shows the same nop).
 */
ADDRESS(0x8002ec20, 0xc0)
void cd_sector_to_loc(volatile CdlLOC *pos, u32 sector) {
    pos->minute = int_to_bcd(sector / (60 * 75));
    sector %= 60 * 75;
    pos->second = int_to_bcd(sector / 75);
    pos->sector = int_to_bcd(sector % 75);
    pos->track = 0;
}

ADDRESS(0x8002ece0, 0x40)
void cd_loc_add_sectors(CdlLOC *pos, int offset, CdlLOC *out) {
    cd_sector_to_loc(out, cd_loc_to_sector(pos) + offset);
}

ADDRESS(0x8002ed20, 0x54)
int cd_checksum_mismatch(void *data, int sectors) {
    u32 *words = data;
    u32 sum = 0x12345678;
    int last = (sectors << 9) - 1;
    int count = last;
    u32 *p = words;

    while (count--) {
        sum += *p++;
    }

    return sum != words[last];
}

/* Reads sectors at double speed until a read completes (no wait for the
 * request ring, unlike ST.EXE's copy). */
ADDRESS(0x8002ed74, 0xe0)
void cd_read_sectors(CdlLOC *loc, u_long *buf, int sectors) {
    u_char result[8];
    int n;

    result[0] = CdlModeSpeed;
    CdControlB(CdlSetmode, result, 0);
    VSync(3);
    for (;;) {
        while (!CdControl(CdlSetloc, (u_char *)loc, 0))
            ;

        if (!CdRead(sectors, buf, CdlModeSpeed)) {
            CdSync(0, result);
            continue;
        }

        while ((n = CdReadSync(1, result)) > 0) {
            loading_screen_step();
        }

        CdControl(CdlPause, 0, 0);
        if (n == 0) {
            break;
        }
    }
}

ADDRESS(0x8002ee54, 0x3c)
void cd_read_file_extent(u_long *buf, StFileExtent *file, u32 size) {
    if (size == 0) {
        size = file->size;
    }

    cd_read_sectors(&file->pos, buf, (size + 2047) >> 11);
}

/* Reads an archive member whole, rereading until its checksum holds;
 * returns its sector count (0 for an empty member, which VS skips). */
ADDRESS(0x8002ee90, 0xac)
int cd_read_member(int archive_arg, int member_arg, u_long *buf) {
    u16 archive = archive_arg;
    u16 member = member_arg;
    VsArchive *a = &vs_cd_state.archives[archive];
    u16 start = a->sectors[member];
    CdlLOC loc;
    int sectors = -start + a->sectors[member + 1];

    KF_PORT_TAKE_OVER(vs_cd_read_member, &a->file.pos, start, sectors, buf);
    if (sectors == 0) {
        return 0;
    }

    cd_loc_add_sectors(&a->file.pos, start, &loc);
    do {
        cd_read_sectors(&loc, buf, sectors);
    } while (cd_checksum_mismatch(buf, sectors));

    return sectors;
}

/*
 * Reads file `name` whole (or its first `size` bytes) into buf, pausing
 * the drive until the search succeeds; returns 0.
 */
ADDRESS(0x8002ef3c, 0x90)
int load_file(u_long *buf, char *name, u32 size) {
    char path[64]; /* unused */
    CdlFILE file;
    u_char param[8]; /* unused */
    CdlFILE *entry = &file;

retry:
    if (!CdSearchFile(entry, name)) {
        CdControl(CdlPause, 0, 0);
        goto retry;
    }

    if (size == 0) {
        size = file.size;
    }

    cd_read_sectors(&entry->pos, buf, (size + 2047) >> 11);

    return 0;
}
