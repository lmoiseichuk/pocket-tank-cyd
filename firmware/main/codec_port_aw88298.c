/* codec_port_aw88298.c - codec_port.h on the M5Stack CoreS3 SE. The AW88298
 * is an I2S amplifier with no codec before it, held in reset between sounds;
 * a reset clears its registers, so each start writes them again (values from
 * M5Unified). */
#include "codec_port.h"
#include "cores3se_board.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define AW88298_ADDR 0x36
static const char *TAG = "codec";
static i2c_master_dev_handle_t s_dev;

static bool wr(uint8_t reg, uint16_t val) {
    const uint8_t b[3] = { reg, (uint8_t)(val >> 8), (uint8_t)val };
    return i2c_master_transmit(s_dev, b, 3, 100) == ESP_OK;
}

bool codec_port_present(void) { return s_dev != NULL; }
void codec_port_settled(void) { }
void codec_port_down(void) { if (s_dev && !cores3se_amp_reset(true)) ESP_LOGW(TAG, "AW88298: reset write FAILED"); }
void codec_port_dump(void) { ESP_LOGI(TAG, "AW88298 %s", s_dev ? "present" : "not found"); }
bool codec_port_mic_adc_down(i2c_master_bus_handle_t bus, uint8_t addr) { (void)bus; (void)addr; return false; }

bool codec_port_up(void) {
    if (!s_dev || !cores3se_amp_reset(false)) return false;
    vTaskDelay(pdMS_TO_TICKS(5));
    return wr(0x61, 0x0673)      /* boost off */
        && wr(0x04, 0x4040)      /* I2S and the amplifier on */
        && wr(0x05, 0x0008)
        && wr(0x06, 0x14C3)      /* 16 kHz, 16-bit */
        && wr(0x0C, 0x0064);     /* volume */
}

bool codec_port_init(i2c_master_bus_handle_t bus) {
    if (!bus || !cores3se_amp_reset(false)) return false;
    vTaskDelay(pdMS_TO_TICKS(5));
    const bool found = i2c_master_probe(bus, AW88298_ADDR, 50) == ESP_OK;
    const i2c_device_config_t cfg = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = AW88298_ADDR, .scl_speed_hz = 400000 };
    if (found && i2c_master_bus_add_device(bus, &cfg, &s_dev) != ESP_OK) s_dev = NULL;
    cores3se_amp_reset(true);
    codec_port_dump();
    return s_dev != NULL;
}
