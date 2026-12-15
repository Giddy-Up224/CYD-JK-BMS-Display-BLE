#include "touch.h"
#include "board/board.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

[[maybe_unused]] static const char *TAG = "Touch";

#if defined(TOUCH_FT6336)
#include "driver/i2c_master.h"

static const uint8_t FT6336_ADDR = 0x38;
static const uint8_t REG_TD_STATUS = 0x02;  // touch count, then P1 XH XL YH YL
static i2c_master_dev_handle_t dev_ = nullptr;

esp_err_t touchInit() {
    gpio_config_t rst = {};
    rst.pin_bit_mask = 1ULL << TOUCH_RST;
    rst.mode = GPIO_MODE_OUTPUT;
    gpio_config(&rst);
    gpio_set_level(TOUCH_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(TOUCH_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(300));

    i2c_master_bus_config_t busConfig = {};
    busConfig.i2c_port = I2C_NUM_0;
    busConfig.sda_io_num = TOUCH_SDA;
    busConfig.scl_io_num = TOUCH_SCL;
    busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    busConfig.glitch_ignore_cnt = 7;
    busConfig.flags.enable_internal_pullup = true;  // 4.7k on the board too
    i2c_master_bus_handle_t bus;
    esp_err_t err = i2c_new_master_bus(&busConfig, &bus);
    if(err != ESP_OK) return err;

    i2c_device_config_t devConfig = {};
    devConfig.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    devConfig.device_address = FT6336_ADDR;
    devConfig.scl_speed_hz = 400000;
    err = i2c_master_bus_add_device(bus, &devConfig, &dev_);
    if(err != ESP_OK) return err;

    err = i2c_master_probe(bus, FT6336_ADDR, 50);
    if(err != ESP_OK) ESP_LOGE(TAG, "FT6336 not found: %s", esp_err_to_name(err));
    return err;
}

bool touchRead(int16_t &x, int16_t &y) {
    uint8_t reg = REG_TD_STATUS;
    uint8_t d[5];
    if(i2c_master_transmit_receive(dev_, &reg, 1, d, sizeof(d), 20) != ESP_OK) return false;
    uint8_t touches = d[0] & 0x0F;
    if(touches == 0 || touches > 2) return false;
    int16_t px = ((d[1] & 0x0F) << 8) | d[2];  // portrait, 0..239
    int16_t py = ((d[3] & 0x0F) << 8) | d[4];  // portrait, 0..319
    int16_t sx = TOUCH_SWAP_XY ? py : px;
    int16_t sy = TOUCH_SWAP_XY ? px : py;
    if(TOUCH_INVERT_X) sx = LCD_H_RES - 1 - sx;
    if(TOUCH_INVERT_Y) sy = LCD_V_RES - 1 - sy;
    if(sx < 0 || sx >= LCD_H_RES || sy < 0 || sy >= LCD_V_RES) return false;
    x = sx;
    y = sy;
    return true;
}

#elif defined(TOUCH_XPT2046)
#include "esp_rom_sys.h"

// Bit-banged SPI, mode 0. A few microseconds per bit is plenty for the XPT2046.
static uint16_t transfer(uint8_t command) {
    for(int i = 7; i >= 0; i--) {
        gpio_set_level(TOUCH_MOSI, (command >> i) & 1);
        esp_rom_delay_us(1);
        gpio_set_level(TOUCH_CLK, 1);
        esp_rom_delay_us(1);
        gpio_set_level(TOUCH_CLK, 0);
    }
    gpio_set_level(TOUCH_MOSI, 0);
    // 12-bit result in the next 16 clocks (busy bit, 12 bits, 3 zeros)
    uint16_t value = 0;
    for(int i = 0; i < 16; i++) {
        gpio_set_level(TOUCH_CLK, 1);
        esp_rom_delay_us(1);
        value = (value << 1) | gpio_get_level(TOUCH_MISO);
        gpio_set_level(TOUCH_CLK, 0);
        esp_rom_delay_us(1);
    }
    return (value >> 3) & 0x0FFF;
}

esp_err_t touchInit() {
    gpio_config_t out = {};
    out.pin_bit_mask = (1ULL << TOUCH_CLK) | (1ULL << TOUCH_MOSI) | (1ULL << TOUCH_CS);
    out.mode = GPIO_MODE_OUTPUT;
    gpio_config(&out);
    gpio_config_t in = {};
    in.pin_bit_mask = (1ULL << TOUCH_MISO) | (1ULL << TOUCH_IRQ);
    in.mode = GPIO_MODE_INPUT;  // input-only pins: no internal pull-ups
    gpio_config(&in);
    gpio_set_level(TOUCH_CS, 1);
    gpio_set_level(TOUCH_CLK, 0);
    return ESP_OK;
}

static int16_t scale(int raw, int rawMin, int rawMax, int size) {
    int v = (raw - rawMin) * (size - 1) / (rawMax - rawMin);
    return static_cast<int16_t>(v < 0 ? 0 : v >= size ? size - 1 : v);
}

static const int Z_THRESHOLD = 300;

static int pressure() {
    return transfer(0xB1) + 4095 - transfer(0xC1);  // Z1 + (4095 - Z2)
}

// Mean of the samples without the lowest and highest
static int trimmedMean(int *v, int n) {
    int sum = 0, lo = v[0], hi = v[0];
    for(int i = 0; i < n; i++) {
        sum += v[i];
        if(v[i] < lo) lo = v[i];
        if(v[i] > hi) hi = v[i];
    }
    return (sum - lo - hi) / (n - 2);
}

// False if the panel isn't pressed firmly the whole time
bool touchRead(int16_t &x, int16_t &y) {
    // IRQ goes low while the panel is pressed
    if(gpio_get_level(TOUCH_IRQ)) return false;
    gpio_set_level(TOUCH_CS, 0);
    int zBefore = pressure();
    const int samples = 6;
    int rx[samples], ry[samples];
    transfer(0xD1);  // the first conversion after switching is noisy
    for(int i = 0; i < samples; i++) {
        rx[i] = transfer(0xD1);  // X
        ry[i] = transfer(0x91);  // Y
    }
    int zAfter = pressure();
    transfer(0x90);  // power down, keep IRQ on
    gpio_set_level(TOUCH_CS, 1);
    // a finger landing or lifting gives readings pulled towards a corner
    if(zBefore < Z_THRESHOLD || zAfter < Z_THRESHOLD) return false;
    int rawX = trimmedMean(rx, samples);
    int rawY = trimmedMean(ry, samples);
    if(TOUCH_SWAP_XY) {
        int t = rawX;
        rawX = rawY;
        rawY = t;
    }
    x = scale(rawX, TOUCH_RAW_X_MIN, TOUCH_RAW_X_MAX, LCD_H_RES);
    y = scale(rawY, TOUCH_RAW_Y_MIN, TOUCH_RAW_Y_MAX, LCD_V_RES);
    return true;
}

#endif
