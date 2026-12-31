/* cores3se_board.c - see cores3se_board.h. Rails and values follow M5Stack's
 * own CoreS3 start-up (M5GFX / M5Unified). */
#include "cores3se_board.h"
#include "i2c_guard.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "cores3se";
static i2c_master_dev_handle_t s_pmic, s_io;

static bool wr(i2c_master_dev_handle_t d, uint8_t reg, uint8_t val) {
    const uint8_t b[2] = { reg, val };
    return d && i2c_master_transmit(d, b, 2, 100) == ESP_OK;
}
/* set and clear bits; a register that cannot be read is left alone */
static bool bits(i2c_master_dev_handle_t d, uint8_t reg, uint8_t set, uint8_t clear) {
    uint8_t v;
    if (!d) return false;
    i2c_guard_lock();
    const bool ok = i2c_master_transmit_receive(d, &reg, 1, &v, 1, 100) == ESP_OK && wr(d, reg, (uint8_t)((v & ~clear) | set));
    i2c_guard_unlock();
    return ok;
}

bool cores3se_board_init(i2c_master_bus_handle_t bus) {
    i2c_device_config_t cfg = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = 0x34, .scl_speed_hz = 400000 };
    if (i2c_master_bus_add_device(bus, &cfg, &s_pmic) != ESP_OK) return false;
    cfg.device_address = 0x58;
    if (i2c_master_bus_add_device(bus, &cfg, &s_io) != ESP_OK) return false;

    /* AXP2101. 0x90: b0-b3 ALDO1-4, b4-b5 BLDO1-2, b7 DLDO1 (the backlight) */
    bool ok = bits(s_pmic, 0x23, 0, 0x1F);       /* a rail's dip must not latch the chip off */
    ok = bits(s_pmic, 0x90, 0, 0x80) && ok;      /* dark until the first frame */
    ok = wr(s_pmic, 0x92, 18 - 5) && ok;         /* ALDO1 1.8 V: the amplifier */
    ok = wr(s_pmic, 0x94, 33 - 5) && ok;         /* ALDO3 3.3 V */
    ok = wr(s_pmic, 0x95, 33 - 5) && ok;         /* ALDO4 3.3 V: the TF card */
    ok = bits(s_pmic, 0x90, 0x3F, 0) && ok;
    ok = bits(s_pmic, 0x27, 0x10, 0x30) && ok;   /* the power key: a long press is 1.5 s */

    /* AW9523B: P0_0 touch reset, P0_2 amplifier reset, P1_1 panel reset */
    ok = bits(s_io, 0x02, 0, 0x05) && ok;
    ok = bits(s_io, 0x03, 0, 0x03) && ok;
    ok = wr(s_io, 0x04, 0x18) && ok;             /* directions (1 = input) */
    ok = wr(s_io, 0x05, 0x0C) && ok;
    ok = wr(s_io, 0x11, 0x10) && ok;             /* port 0 push-pull */
    ok = wr(s_io, 0x12, 0xFF) && ok;             /* GPIO, not LED drive */
    ok = wr(s_io, 0x13, 0xFF) && ok;
    vTaskDelay(pdMS_TO_TICKS(20));
    ok = bits(s_io, 0x02, 0x01, 0) && ok;
    ok = bits(s_io, 0x03, 0x03, 0) && ok;        /* the amplifier stays in reset until a sound */
    vTaskDelay(pdMS_TO_TICKS(120));
    if (ok) ESP_LOGI(TAG, "supplies up, panel and touch out of reset");
    else ESP_LOGE(TAG, "a supply or reset write FAILED");
    return ok;
}

/* DLDO1, 2.5 to 3.3 V: the LEDs are dark below that */
void cores3se_backlight(uint8_t level) {
    if (level) wr(s_pmic, 0x99, (uint8_t)((level + 641) >> 5));
    bits(s_pmic, 0x90, level ? 0x80 : 0, level ? 0 : 0x80);
}

bool cores3se_amp_reset(bool in_reset) { return bits(s_io, 0x02, in_reset ? 0 : 0x04, in_reset ? 0x04 : 0); }
