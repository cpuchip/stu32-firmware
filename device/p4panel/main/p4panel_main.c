/* p4panel_main: the calculator on Elecrow's CrowPanel Advance 10.1 (ESP32-P4, 1024x600 MIPI-DSI IPS, GT911 touch),
 * a desk calculator for development (T404). It is the stand-in's calculator stood on its side (Michael's A313:
 * portrait): firmware/portrait.c lays out the LS027's 400x240 frame over the 43 keys from layout/stu32-v0.json on a
 * 600x1024 canvas, drawn by the stand-in's own key drawing, turned a quarter onto the 1024x600 panel; app.c does
 * everything a key does. So the panel is the firmware at this commit. Which edge is up is FLIP (the console), kept
 * in NVS.
 *
 * Board facts: the panel's controller is an EK79007 on 2 DSI lanes, driven through Espressif's esp_lcd_ek79007
 * component (Apache-2.0; Michael's A315) and its timing for this 1024x600 panel. The DSI PHY takes the P4's LDO 3 at 2.5 V and the
 * panel LDO 4 at 3.3 V; the backlight is GPIO 31. The GT911 is on I2C SDA 45 / SCL 46, reset GPIO 40 (free with 2 DSI
 * lanes), INT 42; its registers are read as the stand-in reads them (Goodix's Programming Guide). No Elecrow code.
 *
 * Unlike the calculator: mains powered, so no deep sleep (OFF turns the backlight off until a touch), no piezo (the
 * console says what would sound, as on the stand-in), no gauge, and a wall clock lost at a power cut. The memory is
 * saved in abstate and the apps' saves in abapps, as on Rev A (partitions.csv); an update writes the app only.
 *
 * Tasks, as the stand-in's: touch (polls the GT911, queues the key under a press), console (K<n>, X, SAVE, ...), and
 * calc (app.c's keys, slices, saves; draws into the framebuffer). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_ek79007.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_ops.h"
#include "esp_ldo_regulator.h"
#include "esp_partition.h"
#include "esp_random.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "app.h"
#include "calc.h"
#include "keymap.h"
#include "screen.h"
#include "portrait.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "state.h"
#include "store.h"
#include "dev_common.h"

#define PANEL_W 1024
#define PANEL_H 600
#define PIN_BACKLIGHT 31
#define PIN_SDA 45
#define PIN_SCL 46
#define PIN_TP_RST 40
#define PIN_TP_INT 42
#define GT911_ADDR 0x5D

static volatile bool keytime;
enum { EV_KEY = 0, EV_OP, EV_DUMP, EV_SAVE, EV_WIPE, EV_RESTART, EV_TOUCHED, EV_TIME, EV_KEYUP, EV_FRAMEBENCH,
       EV_FRAMECRC, EV_FRAME, EV_FLIP, EV_DPISTAT, EV_PSRAMSTRESS };
static char time_text[16];

typedef struct {
    int kind, a, b;
} event;

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t tp;
static esp_lcd_panel_handle_t panel;
static uint16_t *fbs[2];                        /* the DPI's two framebuffers, PANEL_W x PANEL_H RGB565, in PSRAM */
static int front;                               /* the one being scanned out; the other is drawn into */
static int stale[4];                            /* the rectangle the back buffer is behind the front by: x, y, w, h */
static volatile uint32_t refreshes;             /* the DPI's end-of-frame callbacks, counted (DPISTAT) */
static SemaphoreHandle_t vsync;                 /* given at every end of frame */

/* the DMA's end of frame (esp_lcd_panel_dpi.c: the next frame starts from the buffer draw_bitmap last named) */
static IRAM_ATTR bool on_refresh(esp_lcd_panel_handle_t p, esp_lcd_dpi_panel_event_data_t *d, void *ctx)
{
    (void)p, (void)d, (void)ctx;
    refreshes++;
    BaseType_t woke = pdFALSE;
    xSemaphoreGiveFromISR(vsync, &woke);
    return woke == pdTRUE;
}
static QueueHandle_t events;

static ls027_frame frame;
static uint8_t *keys_img;                       /* the keyboard image, panel orientation (PT_IMG_BYTES), in PSRAM */
static int flip;                                /* which edge is up (portrait.h), from NVS */

static ab_calc *calc;
static app_state app;
static uint8_t *image;
#define IMAGE_CAP (256u * 1024u)
/* The stand-in's 32 KB (the core's deepest use measured 27 KB on the S3, unit 016), plus 2 KB: on the P4, babal's
   bb_player_tick takes a 1,328-byte frame (1,392 by -fstack-usage) where the games' budget is 1,024 (abacus #25048
   ruling 1). The P4's own high-water mark is step 4's to measure, BABAL played. */
#define CALC_STACK (32768 + 2048)
static ab_flash flash, apps_flash;
static ab_store_ring state_ring, apps_ring;
static bool memory_clear_msg;

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

/* ---- touch ---- */

/* The GT911 bus recovery, from the old panel build (stu32-hardware devices/p4-panel main/touch.c at ef82d74, ours): an
   MCU reset doesn't reset the GT911, which can be left holding SDA low, and the I2C master then waits for an idle bus
   forever. With this, 3 of 3 boots were clean; without it, 2 of 3 hung. The line levels are logged (the instrument),
   SCL is clocked nine times while SDA is low, and the GT911's reset is pulsed with INT held low, so it takes 0x5D
   (GT911 datasheet 6.1, as the stand-in does it). */
static void i2c_recover(void)
{
    gpio_config_t in = {.pin_bit_mask = (1ULL << PIN_SDA) | (1ULL << PIN_SCL), .mode = GPIO_MODE_INPUT,
                        .pull_up_en = GPIO_PULLUP_ENABLE};
    gpio_config(&in);
    esp_rom_delay_us(50);
    int sda0 = gpio_get_level(PIN_SDA), scl0 = gpio_get_level(PIN_SCL);
    gpio_config_t scl = {.pin_bit_mask = 1ULL << PIN_SCL, .mode = GPIO_MODE_OUTPUT_OD, .pull_up_en = GPIO_PULLUP_ENABLE};
    gpio_config(&scl);
    for (int i = 0; i < 9 && gpio_get_level(PIN_SDA) == 0; i++) {
        gpio_set_level(PIN_SCL, 0);
        esp_rom_delay_us(10);
        gpio_set_level(PIN_SCL, 1);
        esp_rom_delay_us(10);
    }
    gpio_config_t out = {.pin_bit_mask = (1ULL << PIN_TP_RST) | (1ULL << PIN_TP_INT), .mode = GPIO_MODE_OUTPUT};
    gpio_config(&out);
    gpio_set_level(PIN_TP_INT, 0);
    gpio_set_level(PIN_TP_RST, 0);
    esp_rom_delay_us(20000);
    gpio_set_level(PIN_TP_RST, 1);
    esp_rom_delay_us(60000);
    gpio_set_direction(PIN_TP_INT, GPIO_MODE_INPUT);
    gpio_config(&in);
    esp_rom_delay_us(50);
    printf("touch: i2c lines before recovery SDA=%d SCL=%d, after SDA=%d SCL=%d\n", sda0, scl0, gpio_get_level(PIN_SDA),
           gpio_get_level(PIN_SCL));
}

static void touch_init(void)
{
    i2c_recover();
    vTaskDelay(pdMS_TO_TICKS(100));
    i2c_master_bus_config_t bc = {.i2c_port = 0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
                                  .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
                                  .flags.enable_internal_pullup = true};
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));
    i2c_device_config_t d = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = GT911_ADDR, .scl_speed_hz = 400000};
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &d, &tp));
    uint8_t reg[2] = {0x81, 0x40}, id[4] = {0};
    esp_err_t e = i2c_master_transmit_receive(tp, reg, 2, id, 4, 100);
    printf("touch: GT911 id '%.3s' (%s)\n", (char *)id, esp_err_to_name(e));
}

/* the GT911's first point, if it has new data (Programming Guide 3.3, 5): false when not ready */
static bool tp_read(int *x, int *y, int *n)
{
    uint8_t reg[2] = {0x81, 0x4E}, st = 0, p[8];
    if (i2c_master_transmit_receive(tp, reg, 2, &st, 1, 50) != ESP_OK || !(st & 0x80)) return false;
    *n = st & 0x0F;
    if (*n > 0) {
        uint8_t preg[2] = {0x81, 0x4F};
        if (i2c_master_transmit_receive(tp, preg, 2, p, 8, 50) != ESP_OK) return false;
        *x = p[1] | p[2] << 8;
        *y = p[3] | p[4] << 8;
    }
    uint8_t clr[3] = {0x81, 0x4E, 0x00};
    i2c_master_transmit(tp, clr, 3, 50);
    return true;
}

/* ---- the panel ---- */

static void backlight(bool on)
{
    gpio_set_level(PIN_BACKLIGHT, on);
}

static void screen_init(void)
{
    esp_ldo_channel_handle_t ldo3 = NULL, ldo4 = NULL;     /* the DSI PHY at 2.5 V, the panel at 3.3 V */
    esp_ldo_channel_config_t c3 = {.chan_id = 3, .voltage_mv = 2500}, c4 = {.chan_id = 4, .voltage_mv = 3300};
    ESP_ERROR_CHECK(esp_ldo_acquire_channel(&c3, &ldo3));
    ESP_ERROR_CHECK(esp_ldo_acquire_channel(&c4, &ldo4));
    gpio_config_t bl = {.pin_bit_mask = 1ULL << PIN_BACKLIGHT, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&bl);
    backlight(false);

    esp_lcd_dsi_bus_handle_t dsi;
    esp_lcd_dsi_bus_config_t bus_cfg = EK79007_PANEL_BUS_DSI_2CH_CONFIG();
    ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&bus_cfg, &dsi));
    esp_lcd_panel_io_handle_t io;
    esp_lcd_dbi_io_config_t io_cfg = EK79007_PANEL_IO_DBI_CONFIG();
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_dbi(dsi, &io_cfg, &io));
    /* Michael's A315 (A): Espressif's EK79007 driver and its timing for this 1024x600 panel (esp_lcd_ek79007 1.0.4:
       52 MHz, hsync 160/10/160, vsync 23/1/12, back porch, pulse, front porch); the boot line prints it */
    esp_lcd_dpi_panel_config_t dpi = EK79007_1024_600_PANEL_60HZ_CONFIG(LCD_COLOR_PIXEL_FORMAT_RGB565);
#if P4PANEL_PANEL_TIMING
    /* the test build Michael allowed for the flicker (T404, "Yes, try both"): the timing this panel ran on under its
       old build, 51 MHz, hsync 160/70/160, vsync 23/10/12 (the step 1 table, work/t404-p4-panel.md) */
    dpi.dpi_clock_freq_mhz = 51;
    dpi.video_timing.hsync_pulse_width = 70;
    dpi.video_timing.vsync_pulse_width = 10;
#endif
    /* The clock: IDF 5.4.2 makes the DPI clock as a source over an integer (mipi_dsi_hal.c:253-258), and the sources
       are XTAL 40, PLL_F160M and PLL_F240M (the default). So 52 or 51 asked of 240 truncate to 240/4 = 60 MHz, which is
       what the panel ran at (abacus's DPISTAT, 69.73 and 65.74 Hz). Neither can be made at all; 160/3 = 53.33 is the
       nearest above both (basecamp's ruling on T404, under Michael's A319 note, "Try whatever you like on the
       calculator p4"). The boot line prints what is made. */
    dpi.dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_PLL_F160M;
    dpi.dpi_clock_freq_mhz = 53;
    dpi.num_fbs = 2;                            /* drawn into the one not scanned, swapped at the end of a frame */
    /* the clock IDF 5.4.2 makes: its source divided by an integer, src / (src / asked), truncating
       (mipi_dsi_hal.c:253-258); PLL_F240M is the default source, PLL_F160M the other PLL */
    unsigned src_mhz = dpi.dpi_clk_src == MIPI_DSI_DPI_CLK_SRC_PLL_F160M ? 160 : 240;
    unsigned div = src_mhz / (unsigned)dpi.dpi_clock_freq_mhz;
    printf("panel: DPI asked %u MHz, made %u/%u = %.2f MHz (%s), %u x %u, h %u/%u/%u, v %u/%u/%u (back porch, pulse, front porch)\n",
           (unsigned)dpi.dpi_clock_freq_mhz, src_mhz, div, (double)src_mhz / div,
           src_mhz == 160 ? "PLL_F160M" : "PLL_F240M", (unsigned)dpi.video_timing.h_size, (unsigned)dpi.video_timing.v_size,
           (unsigned)dpi.video_timing.hsync_back_porch, (unsigned)dpi.video_timing.hsync_pulse_width,
           (unsigned)dpi.video_timing.hsync_front_porch, (unsigned)dpi.video_timing.vsync_back_porch,
           (unsigned)dpi.video_timing.vsync_pulse_width, (unsigned)dpi.video_timing.vsync_front_porch);
    ek79007_vendor_config_t vc = {.mipi_config = {.dsi_bus = dsi, .dpi_config = &dpi, .lane_num = 2}};
    esp_lcd_panel_dev_config_t pc = {.reset_gpio_num = -1, .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
                                     .bits_per_pixel = 16, .vendor_config = &vc};
    ESP_ERROR_CHECK(esp_lcd_new_panel_ek79007(io, &pc, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    void *fb0 = NULL, *fb1 = NULL;
    ESP_ERROR_CHECK(esp_lcd_dpi_panel_get_frame_buffer(panel, 2, &fb0, &fb1));
    fbs[0] = fb0;
    fbs[1] = fb1;
    vsync = xSemaphoreCreateBinary();
    esp_lcd_dpi_panel_event_callbacks_t cbs = {.on_refresh_done = on_refresh};
    ESP_ERROR_CHECK(esp_lcd_dpi_panel_register_event_callbacks(panel, &cbs, NULL));
    for (int b = 0; b < 2; b++) {
        for (int i = 0; i < PANEL_W * PANEL_H; i++) fbs[b][i] = SI_PALETTE[SI_BG];
        esp_lcd_panel_draw_bitmap(panel, 0, 0, PANEL_W, PANEL_H, fbs[b]);  /* the cache written back */
    }
    esp_lcd_panel_draw_bitmap(panel, 0, 0, PANEL_W, PANEL_H, fbs[0]);      /* fbs[0] scanned first */
    front = 0;
    memset(stale, 0, sizeof stale);
    backlight(true);
}

/* A change is composed (portrait.c) into the buffer not being scanned: the bounding box of its own rectangle and the
   one that buffer is still behind by from the last change (the frame's 240x400 twice is just the frame's, once). Those
   rows are written back from the cache; draw_bitmap of a framebuffer's own memory only syncs it and names it the next
   frame's (esp_lcd_panel_dpi.c, IDF 5.4.2). Then one end of frame is waited for, so the old front is no longer being
   read before it is drawn into. The screen changes between frames, never during one (Michael's tear, #25093). */
static void blit(int x, int y, int w, int h)
{
    int back = !front;
    int x0 = x, y0 = y, x1 = x + w, y1 = y + h;
    if (stale[2] > 0 && stale[3] > 0) {
        if (stale[0] < x0) x0 = stale[0];
        if (stale[1] < y0) y0 = stale[1];
        if (stale[0] + stale[2] > x1) x1 = stale[0] + stale[2];
        if (stale[1] + stale[3] > y1) y1 = stale[1] + stale[3];
    }
    pt_view v = {&frame, keys_img, flip};
    pt_compose(&v, fbs[back], x0, y0, x1 - x0, y1 - y0);
    esp_lcd_panel_draw_bitmap(panel, 0, y0, PANEL_W, y1, fbs[back] + (size_t)y0 * PANEL_W);
    xSemaphoreTake(vsync, 0);                   /* an end of frame from before the swap doesn't count */
    xSemaphoreTake(vsync, pdMS_TO_TICKS(50));
    front = back;
    stale[0] = x, stale[1] = y, stale[2] = w, stale[3] = h;
}

static void blit_all(void)
{
    blit(0, 0, PANEL_W, PANEL_H);
}

static void blit_frame(void)
{
    int x, y, w, h;
    pt_frame_on_panel(flip, &x, &y, &w, &h);
    blit(x, y, w, h);
}

/* PSRAMSTRESS: 1 MB blocks copied back and forth in PSRAM until stress_until, on the calling core */
static int64_t stress_until;
static SemaphoreHandle_t stress_done;
static volatile uint64_t stress_mb0;

static uint64_t stress_copy(void)
{
    uint8_t *a = heap_caps_malloc(2u << 20, MALLOC_CAP_SPIRAM);
    uint64_t mb = 0;
    if (!a) return 0;
    while (esp_timer_get_time() < stress_until) {
        memcpy(a, a + (1u << 20), 1u << 20);
        memcpy(a + (1u << 20), a, 1u << 20);
        mb += 2;
    }
    free(a);
    return mb;
}

static void stress_task(void *arg)
{
    (void)arg;
    stress_mb0 = stress_copy();
    xSemaphoreGive(stress_done);
    vTaskDelete(NULL);
}

/* FLIP: which edge is up, kept across boots */
static int flip_load(void)
{
    nvs_handle_t h;
    uint8_t v = 0;
    if (nvs_open("p4panel", NVS_READONLY, &h) == ESP_OK) {
        nvs_get_u8(h, "flip", &v);
        nvs_close(h);
    }
    return v ? 1 : 0;
}

static void flip_save(int v)
{
    nvs_handle_t h;
    if (nvs_open("p4panel", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, "flip", (uint8_t)v);
    nvs_commit(h);
    nvs_close(h);
}

/* ---- the store on abstate and abapps (as the stand-in's) ---- */

static int fl_erase(void *ctx, uint32_t off, uint32_t len)
{
    return esp_partition_erase_range(ctx, off, len) == ESP_OK ? 0 : -1;
}

static int fl_write(void *ctx, uint32_t off, const void *src, uint32_t len)
{
    return esp_partition_write(ctx, off, src, len) == ESP_OK ? 0 : -1;
}

static int fl_read(void *ctx, uint32_t off, void *dst, uint32_t len)
{
    return esp_partition_read(ctx, off, dst, len) == ESP_OK ? 0 : -1;
}

static void store_init(void)
{
    const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, 0x40, "abstate");
    if (!p) {
        printf("store: no abstate partition\n");
        return;
    }
    flash = (ab_flash){(void *)p, 4096, p->size / 2, fl_erase, fl_write, fl_read, &state_ring};
    const esp_partition_t *q = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, 0x41, "abapps");
    if (q) apps_flash = (ab_flash){(void *)q, 4096, q->size / 2, fl_erase, fl_write, fl_read, &apps_ring};
    else printf("store: no abapps partition\n");
}

static uint8_t *apps_buf;

static void apps_save(void)
{
    if (!app.apps_dirty || !apps_flash.ctx || !apps_buf) return;
    size_t n = app_saves_image(&app, apps_buf, APP_SAVES_IMG_MAX);
    int rc = n ? ab_store_save(&apps_flash, apps_buf, (uint32_t)n) : -1;
    printf("apps: saves %u bytes, %s\n", (unsigned)n, rc == 0 ? "ok" : "FAILED");
    if (rc == 0) app.apps_dirty = false;
}

static void apps_load(void)
{
    uint32_t n = apps_flash.ctx && apps_buf ? ab_store_load(&apps_flash, apps_buf, APP_SAVES_IMG_MAX) : 0;
    printf("apps: %s\n", n && app_saves_load(&app, apps_buf, n) ? "saves loaded" : "no saves");
}

static uint32_t last_image;

static void save(void)
{
    size_t n = dev_image_save(calc, &app.set, NULL, 0);
    if (!flash.ctx || n == 0 || n > IMAGE_CAP) {
        printf("save: not saved (%u bytes)\n", (unsigned)n);
        return;
    }
    dev_image_save(calc, &app.set, image, IMAGE_CAP);
    int64_t t0 = esp_timer_get_time();
    int rc = ab_store_save(&flash, image, (uint32_t)n);
    printf("save: %u bytes, %s, %lld ms\n", (unsigned)n, rc == 0 ? "ok" : "FAILED",
           (long long)((esp_timer_get_time() - t0) / 1000));
    if (rc == 0) {
        app_saved(&app);
        last_image = (uint32_t)n;
    }
}

static dev_settings loaded;

static void load(void)
{
    uint32_t n = flash.ctx ? ab_store_load(&flash, image, IMAGE_CAP) : 0;
    abn_status st = n ? dev_image_load(calc, &loaded, image, n) : ABN_BAD_IMAGE;
    if (st == ABN_OK) {
        printf("load: %u bytes ok\n", (unsigned)n);
    } else {
        ab_memory_clear(calc);
        dev_settings_default(&loaded);
        memory_clear_msg = true;
        printf("load: %s: MEMORY CLEAR\n", n ? "image refused" : "no image");
    }
}

/* ---- drawing ---- */

static si_keys_state keys_drawn = {-1, false, -1, false};

static void render(int busy)
{
    screen_ui ui;
    app_ui(&app, &ui);
    if (busy) ui.busy = busy;
    if (memory_clear_msg) ui.prompt = "MEMORY CLEAR";
    if (!app_draw(&app, &frame)) screen_render(calc, &ui, &frame);
    si_keys_state ks = {app.shift, app.prompt_op >= 0, -1, calc->base == 16};
    if (!si_keys_same(&ks, &keys_drawn)) {  /* the keys changed: everything; else the frame's rectangle only */
        pt_draw_keys(keys_img, flip, &ks);
        keys_drawn = ks;
        blit_all();
    } else {
        blit_frame();
    }
}

static void on_busy(void *ctx, int op)
{
    (void)ctx;
    render(op);
}

/* FRAME (T404): the 400x240 frame as 240 lines of 100 hex digits, so a host can draw the picture with no camera */
static __attribute__((noinline)) void frame_print(void)
{
    render(0);
    printf("frame: 400 240\n");
    for (int y = 0; y < LS027_H; y++) {
        char line[LS027_ROW_BYTES * 2 + 1];
        for (int i = 0; i < LS027_ROW_BYTES; i++) snprintf(line + 2 * i, 3, "%02X", frame.px[y][i]);
        printf("f%03d %s\n", y, line);
    }
    printf("frame: end\n");
}

/* ---- keys ---- */

static void key_pressed(int key)
{
    const km_action *f = km_lookup(key, KM_FACE);
    if ((app.running || app.computing) && f->kind == KM_OP && (f->op == AB_CANCEL || f->op == AB_RS)) {
        app_interrupt(&app);
        event e = {EV_TOUCHED, key, 0};
        xQueueSend(events, &e, 0);
        return;
    }
    event e = {EV_KEY, key, 0};
    xQueueSend(events, &e, 0);
}

static void touch_task(void *arg)
{
    (void)arg;
    bool was_down = false;
    int down_key = -1;
    for (;;) {
        int x = 0, y = 0, n = 0;
        if (tp_read(&x, &y, &n)) {
            bool down = n > 0;
            if (!down && was_down && down_key >= 0) {
                event e = {EV_KEYUP, down_key, 0};
                xQueueSend(events, &e, 0);
                down_key = -1;
            }
            if (down && !was_down) {
                int px, py;                     /* the panel's point on the portrait canvas */
                pt_from_panel(flip, x, y, &px, &py);
                int key = pt_key_at(px, py);
                printf("touch: %d,%d canvas %d,%d key %d\n", x, y, px, py, key);
                if (app.off) {
                    event e = {EV_TOUCHED, -1, 0};      /* any touch wakes it */
                    xQueueSend(events, &e, 0);
                } else if (key >= 0) {
                    key_pressed(key);
                    down_key = key;
                }
            }
            was_down = down;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void console_task(void *arg)
{
    (void)arg;
    char line[64];
    int n = 0;
    for (;;) {
        char ch;
        if (read(STDIN_FILENO, &ch, 1) != 1) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        if (ch != '\n' && ch != '\r') {
            if (n < (int)sizeof line - 1) line[n++] = ch;
            continue;
        }
        line[n] = 0;
        n = 0;
        event e = {-1, 0, 0};
        if (!strcmp(line, "KEYTIME")) {
            keytime = !keytime;
            printf("keytime: %s\n", keytime ? "on" : "off");
            continue;
        } else if (line[0] == 'K' && line[1] >= '0' && line[1] <= '9') {
            key_pressed(atoi(line + 1));
            continue;
        } else if (line[0] == 'U' && line[1] >= '0' && line[1] <= '9') {
            e = (event){EV_KEYUP, atoi(line + 1), 0};
        } else if (!strcmp(line, "X")) e.kind = EV_DUMP;
        else if (!strcmp(line, "SAVE")) e.kind = EV_SAVE;
        else if (!strcmp(line, "WIPE")) e.kind = EV_WIPE;
        else if (!strcmp(line, "RESTART")) e.kind = EV_RESTART;
        else if (!strcmp(line, "FRAMEBENCH")) e.kind = EV_FRAMEBENCH;
        else if (!strcmp(line, "FRAMECRC")) e.kind = EV_FRAMECRC;
        else if (!strcmp(line, "FRAME")) e.kind = EV_FRAME;
        else if (!strcmp(line, "FLIP")) e.kind = EV_FLIP;  /* the other edge up, kept */
        else if (!strcmp(line, "DPISTAT")) e.kind = EV_DPISTAT;  /* the DPI's frames counted over 5 s */
        else if (!strcmp(line, "PSRAMSTRESS")) e.kind = EV_PSRAMSTRESS;  /* PSRAM loaded from both cores, 10 s */
        else if (!strncmp(line, "TIME ", 5)) {
            snprintf(time_text, sizeof time_text, "%.15s", line + 5);
            e.kind = EV_TIME;
        }
        if (e.kind >= 0) xQueueSend(events, &e, portMAX_DELAY);
        else if (line[0]) printf("console: ? %s\n", line);
    }
}

static void calc_task(void *arg)
{
    (void)arg;
    pwr_inputs in = {true, true, -1, false};    /* on USB: no charger pins and no gauge, as the stand-in */
    bool was_running = false;
    render(0);
    dev_boot_print();
    printf("P4PANEL READY\n");
    for (;;) {
        event ev;
        uint32_t ms = app_next_wake(&app, &in, now_ms());
        TickType_t wait = ms >= 3600000u ? portMAX_DELAY : pdMS_TO_TICKS(ms);
        bool got = xQueueReceive(events, &ev, wait) == pdTRUE;
        uint32_t now = now_ms();
        if (got && ev.kind == EV_KEY) {
            printf("key %d\n", ev.a);
            memory_clear_msg = false;
            int64_t k0 = esp_timer_get_time();
            app_key(&app, ev.a, now);
            if (keytime) printf("keytime %d: %lld us\n", ev.a, (long long)(esp_timer_get_time() - k0));
        } else if (got && ev.kind == EV_KEYUP) {
            printf("key %d up\n", ev.a);
            app_key_up(&app, ev.a, now);
        } else if (got && ev.kind == EV_TOUCHED) {
            app.last_key_ms = now;
            pwr_activity(&app.pwr, now);
        } else if (got && ev.kind == EV_DUMP) {
            dev_dump(calc, &app);
        } else if (got && ev.kind == EV_SAVE) {
            save();
        } else if (got && ev.kind == EV_WIPE) {
            printf("wipe: %s\n", flash.ctx && esp_partition_erase_range(flash.ctx, 0, 2 * flash.slot_size) == ESP_OK
                                     ? "both slots erased" : "FAILED");
        } else if (got && ev.kind == EV_FRAMEBENCH) {
            /* the usual path (the frame drawn, its rectangle composed and written back), 50 timed; the frame's copy
               alone, 50; the whole panel's copy (a keys change), 10 */
            int64_t t0 = esp_timer_get_time();
            for (int i = 0; i < 50; i++) render(0);
            int64_t t1 = esp_timer_get_time();
            for (int i = 0; i < 50; i++) blit_frame();
            int64_t t2 = esp_timer_get_time();
            for (int i = 0; i < 10; i++) blit_all();
            int64_t t3 = esp_timer_get_time();
            printf("framebench: 50 frames %lld ms (%.1f a second); the frame's copy %lld us; the whole panel %lld us\n",
                   (long long)(t1 - t0) / 1000, 50.0e6 / (double)(t1 - t0), (long long)(t2 - t1) / 50,
                   (long long)(t3 - t2) / 10);
        } else if (got && ev.kind == EV_FRAMECRC) {
            render(0);
            printf("framecrc: rows 21-205 %08lX\n",
                   (unsigned long)ab_crc32((const uint8_t *)frame.px[21], (205 - 21 + 1) * LS027_ROW_BYTES));
        } else if (got && ev.kind == EV_FRAME) {
            frame_print();
        } else if (got && ev.kind == EV_DPISTAT) {
            /* the scan-out's real rate: 52 MHz over (1024+160+10+160) x (600+23+1+12) is 60.38 Hz */
            uint32_t n0 = refreshes;
            int64_t t0 = esp_timer_get_time();
            vTaskDelay(pdMS_TO_TICKS(5000));
            uint32_t n1 = refreshes;
            int64_t t1 = esp_timer_get_time();
            printf("dpistat: %lu frames in %lld ms = %.2f Hz; %lu since boot\n", (unsigned long)(n1 - n0),
                   (long long)(t1 - t0) / 1000, (double)(n1 - n0) * 1e6 / (double)(t1 - t0), (unsigned long)n1);
        } else if (got && ev.kind == EV_PSRAMSTRESS) {
            /* the underrun log's positive control: both cores copying 1 MB blocks in PSRAM for 10 s, while the DPI
               reads its frame from the same PSRAM. IDF logs "underrun happens" for each frame it catches one in. */
            uint32_t n0 = refreshes;
            stress_until = esp_timer_get_time() + 10000000;
            stress_done = xSemaphoreCreateBinary();
            xTaskCreatePinnedToCore(stress_task, "stress", 4096, NULL, 1, NULL, 0);
            uint64_t mb = stress_copy();
            xSemaphoreTake(stress_done, portMAX_DELAY);
            vSemaphoreDelete(stress_done);
            printf("psramstress: 10 s, core 1 copied %llu MB, core 0 %llu MB; %lu frames\n", (unsigned long long)mb,
                   (unsigned long long)stress_mb0, (unsigned long)(refreshes - n0));
        } else if (got && ev.kind == EV_FLIP) {
            flip = !flip;
            flip_save(flip);
            pt_draw_keys(keys_img, flip, &keys_drawn);
            blit_all();
            printf("flip: %d (%s edge up)\n", flip, flip ? "the panel's right" : "the panel's left");
        } else if (got && ev.kind == EV_TIME) {
            int64_t w;
            if (dev_parse_time(&app, now, time_text, &w)) {
                dev_set_wall(NULL, w);
                app_set_wall(&app, w, now);
                printf("time: set %02d:%02d:%02d\n", (int)(w % 86400 / 3600), (int)(w % 3600 / 60), (int)(w % 60));
            } else {
                printf("time: ? %s (hh:mm or hh:mm:ss)\n", time_text);
            }
        } else if (got && ev.kind == EV_RESTART) {
            fflush(stdout);
            esp_restart();
        }
        app_action act = app_tick(&app, &in, now);
        if (app.tone >= 0) {                    /* no buzzer: the console says what would sound */
            printf("tone: use %d level %d\n", app.tone_use, app.tone);
            app.tone = -1;
        }
        apps_save();
        if (app.running != was_running) {
            char stop[32];
            ab_stop_text(calc, stop);
            printf(app.running ? "run: started\n" : "run: stopped (%s)\n", stop);
            was_running = app.running;
        }
        if (act == APP_SAVE) {
            save();
        } else if (act == APP_OFF) {
            save();
            printf("off\n");
            backlight(false);                   /* the panel's off: backlight off until a touch */
            do xQueueReceive(events, &ev, portMAX_DELAY);
            while (ev.kind == EV_KEYUP);
            backlight(true);
            app.off = false;
            pwr_activity(&app.pwr, now_ms());
            printf("on\n");
        }
        if (act == APP_RENDER || got) render(0);
    }
}

static uint32_t clock_cb(void *ctx)
{
    (void)ctx;
    return now_ms();
}

static uint32_t rng_cb(void *ctx)
{
    (void)ctx;
    return esp_random();
}

static void sysinfo_cb(void *ctx, app_sysinfo *o)
{
    (void)ctx;
    o->soc = -1;
    o->chg_n = true;
    o->pgood_n = false;
    o->vbat_uv = 0;
    dev_sysinfo_common(o, flash.ctx && last_image <= flash.slot_size ? flash.slot_size - last_image : 0,
                       flash.ctx ? flash.slot_size : 0);
}

void app_main(void)
{
    dev_boot_count_up();
    static StaticTask_t calc_tcb;
    StackType_t *calc_stack = heap_caps_malloc(CALC_STACK, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    events = xQueueCreate(32, sizeof(event));
    keys_img = heap_caps_malloc(PT_IMG_BYTES, MALLOC_CAP_SPIRAM);
    calc = heap_caps_calloc(1, sizeof *calc, MALLOC_CAP_SPIRAM);
    image = heap_caps_malloc(IMAGE_CAP, MALLOC_CAP_SPIRAM);
    if (!calc_stack || !keys_img || !calc || !image) {
        printf("p4panel: out of memory\n");
        return;
    }
    if (nvs_flash_init() != ESP_OK) {           /* FLIP's NVS: a full or changed partition is started again */
        nvs_flash_erase();
        nvs_flash_init();
    }
    flip = flip_load();
    si_init();
    si_keys_state ks = {0, false, -1, false};
    pt_draw_keys(keys_img, flip, &ks);         /* keys_drawn stays {-1, ...}: the first render draws everything */
    screen_init();
    touch_init();
    store_init();
    ab_init(calc);
    load();
    app_init(&app, calc, now_ms());
    app.busy = on_busy;
    app.set = loaded;
    app_set_wall(&app, dev_wall_now(), now_ms());
    app.set_wall = dev_set_wall;
    app.clock_ms = clock_cb;
    app.sysinfo = sysinfo_cb;
    app.rng = rng_cb;
    app_powered_on(&app);
    {
        uint8_t *u0 = heap_caps_malloc(IMAGE_CAP, MALLOC_CAP_SPIRAM), *u1 = heap_caps_malloc(IMAGE_CAP, MALLOC_CAP_SPIRAM);
        if (!u0 || !u1) {
            heap_caps_free(u0);
            heap_caps_free(u1);
            u0 = u1 = NULL;
        }
        app_undo_buffers(&app, u0, u1, IMAGE_CAP);
        app_graph_buffer(&app, heap_caps_malloc(sizeof(app_graph), MALLOC_CAP_SPIRAM));
        app_ctx_buffer(&app, heap_caps_malloc(APP_CTX_MAX, MALLOC_CAP_SPIRAM), APP_CTX_MAX);
        app_save_buffers(&app, heap_caps_malloc(APP_SAVES_IMG_MAX, MALLOC_CAP_SPIRAM), APP_SAVES_IMG_MAX,
                         heap_caps_malloc(APP_SAVE_MAX, MALLOC_CAP_SPIRAM), APP_SAVE_MAX);
        apps_buf = heap_caps_malloc(APP_SAVES_IMG_MAX, MALLOC_CAP_SPIRAM);
        apps_load();
    }
    printf("p4panel: heap internal %u (largest block %u), PSRAM %u\n",
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    bool ok = xTaskCreateStaticPinnedToCore(calc_task, "calc", CALC_STACK, NULL, 4, calc_stack, &calc_tcb, 1);
    ok = ok && xTaskCreatePinnedToCore(touch_task, "touch", 4096, NULL, 5, NULL, 0) == pdPASS;
    ok = ok && xTaskCreatePinnedToCore(console_task, "console", 4096, NULL, 3, NULL, 0) == pdPASS;
    if (!ok) printf("p4panel: a task could not be created\n");
}
