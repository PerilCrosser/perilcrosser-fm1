/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal (the template this app grew from) */
/* PERILCROSSER, M1: the staff on the screen. The platform's contract with this app (device/unity.c,
 * host/plat_host.c), its store objects, and the app's own build settings. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "PERILCROSSER"
/* The build's version: milestone major.minor, then the fix count (M3.5's first build was 0.3.5). tools/publish_fw.sh
 * names the package after it, and the menu shows it, so a device and a download can be told apart. */
#define APP_VERSION "1.1.0"
#define APP_SPLASH void app_splash(void)  /* the owner's logo at power-on (app/gen/splash.h) */
#define APP_SPLASH_RGB RGB(242, 120, 72)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 120u)      /* one half of the screen: the staff is drawn and blitted in two halves */
#define APP_BTDEV                        /* the Bluetooth MIDI keyboard page (lib/btdev.h) */

/* the store: the panel calibration and the radio's address and pairing (the platform's), and the app's settings */
enum { OBJ_PANEL, OBJ_BLE, OBJ_SETTINGS, OBJ_NOBJ };
#define APP_STORE_MAP {0xDC000u, 0xDE000u, 0xFC000u}

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the score's tables, then the audio engine */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen: the platform's boot picture gives way to it */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */
void app_splash(void);                   /* the first screen at boot */

/* the host simulator's checks (host/plat_host.c "expect") */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
#define APP_HOST_FAILS
int app_host_fails(void);                /* the unit tests, once they were run by the "selftest" command */
#define APP_HOST_MS
void app_host_ms(void);                  /* every simulated millisecond: the render's load, averaged */
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
/* "selftest", "set WHAT N", "view at SLOT MILLI", "view accidentals", "view score" */
#define APP_HOST_REBOOT
void app_host_reboot(void);              /* "reboot": the app's RAM as the device's boot leaves it, so the store's
                                          * settings are read afresh (a reset that only called app_init() kept the
                                          * screen, the modal and the blink's clock - a reboot in name only) */
