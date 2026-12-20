/*
 * nanobitpool.c - stop the iPod nano 7G (firmware 1.1.2) from clamping the SBC
 * max bitpool it offers to the Bluetooth headset's advertised maximum.
 * RAM-only patch: a reboot of the nano restores everything.
 *
 * Firmware (around 0x082CDB98, Thumb):
 *     ldrb r0,[r2,#3]   local max bitpool (53)
 *     ldrb r1,[r1,#3]   remote (headset) max bitpool
 *     cmp  r0,r1
 *     bls  +0
 *     mov  r0,r1        <- 0x082CDB9E, bytes 08 46: r0 = min(local, remote)
 *     strb r0,[r2,#3]
 * Replacing "mov r0,r1" with "nop" (00 bf) leaves r0 = local.
 *
 * Safety: the 8 bytes 88 42 00 d9 08 46 d0 70 at 0x082CDB9A must match, or
 * nothing is written. "Undo" restores 08 46. Bluetooth must be toggled off/on
 * on the nano after patching: the configuration is negotiated at connect.
 * Addresses are valid for iPod nano 7th gen, firmware 1.1.2 only.
 */
#include "hb_sdk.h"
#include "lvgl/lvgl.h"

#define PATCH_ADDR   0x082CDB9Eu
#define CHECK_ADDR   0x082CDB9Au

static const uint8_t k_expect[8] = { 0x88, 0x42, 0x00, 0xd9, 0x08, 0x46, 0xd0, 0x70 };
static lv_obj_t *s_status, *s_bytes;

static void show(void)
{
    volatile uint8_t *p = (volatile uint8_t *)CHECK_ADDR;
    uint8_t b[8];
    int i, match = 1, patched = 1;
    for (i = 0; i < 8; i++) b[i] = p[i];
    for (i = 0; i < 8; i++) if (b[i] != k_expect[i]) match = 0;
    for (i = 0; i < 8; i++) {
        uint8_t want = (i == 4) ? 0x00 : (i == 5) ? 0xbf : k_expect[i];
        if (b[i] != want) patched = 0;
    }
    if (patched) {
        lv_label_set_text(s_status, "PATCHED\nbitpool 53 kept");
        lv_obj_set_style_text_color(s_status, lv_color_hex(0x4ade80), 0);
    } else if (match) {
        lv_label_set_text(s_status, "ORIGINAL\n(not patched)");
        lv_obj_set_style_text_color(s_status, lv_color_hex(0xfde68a), 0);
    } else {
        lv_label_set_text(s_status, "MISMATCH\nnothing written");
        lv_obj_set_style_text_color(s_status, lv_color_hex(0xf87171), 0);
    }
    lv_label_set_text_fmt(s_bytes, "%02x %02x %02x %02x %02x %02x %02x %02x",
                          b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
}

static void write_pair(uint8_t lo, uint8_t hi)
{
    volatile uint8_t *p = (volatile uint8_t *)PATCH_ADDR;
    p[0] = lo;
    p[1] = hi;
    hb_icache_invalidate(CHECK_ADDR & ~31u, 64);
}

static int original_ok(void)
{
    volatile uint8_t *p = (volatile uint8_t *)CHECK_ADDR;
    int i;
    for (i = 0; i < 8; i++) if (p[i] != k_expect[i]) return 0;
    return 1;
}

static void apply(void)
{
    if (original_ok()) write_pair(0x00, 0xbf);
    show();
}

static void on_undo(lv_event_t *e)
{
    volatile uint8_t *p = (volatile uint8_t *)CHECK_ADDR;
    (void)e;
    /* only undo if it is exactly our patch */
    if (p[0] == 0x88 && p[1] == 0x42 && p[2] == 0x00 && p[3] == 0xd9 &&
        p[4] == 0x00 && p[5] == 0xbf && p[6] == 0xd0 && p[7] == 0x70)
        write_pair(0x08, 0x46);
    show();
}

static void on_apply(lv_event_t *e) { (void)e; apply(); }

static void button(lv_obj_t *scr, int y, uint32_t bg, const char *text, lv_event_cb_t cb)
{
    lv_obj_t *b = lv_button_create(scr);
    lv_obj_t *l;
    lv_obj_set_size(b, 216, 48);
    lv_obj_set_pos(b, 12, y);
    lv_obj_set_style_bg_color(b, lv_color_hex(bg), 0);
    lv_obj_set_style_radius(b, 12, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    l = lv_label_create(b);
    lv_label_set_text(l, text);
    lv_obj_center(l);
}

HB_APP_ENTRY(payload_entry)
{
    lv_obj_t *scr = lv_screen_active(), *title, *hint;
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0b1020), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    title = lv_label_create(scr);
    lv_label_set_text(title, "NanoBitpool");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xffffff), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    s_status = lv_label_create(scr);
    lv_obj_set_style_text_font(s_status, &lv_font_montserrat_24, 0);
    lv_obj_set_pos(s_status, 12, 60);
    lv_obj_set_width(s_status, 216);

    s_bytes = lv_label_create(scr);
    lv_obj_set_style_text_font(s_bytes, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_bytes, lv_color_hex(0xa5f3fc), 0);
    lv_obj_set_pos(s_bytes, 12, 130);
    lv_obj_set_width(s_bytes, 216);

    hint = lv_label_create(scr);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(0x94a3b8), 0);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hint, 216);
    lv_obj_set_pos(hint, 12, 156);
    lv_label_set_text(hint, "Then turn Bluetooth off and on, and reconnect the Buds.");

    button(scr, 220, 0x334155, "Re-apply", on_apply);
    button(scr, 276, 0x7f1d1d, "Undo", on_undo);

    apply();
}
