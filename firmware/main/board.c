#include "board.h"
#include "ns_keymap.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "sdmmc_cmd.h"

#define RETURN_ERROR(call)                                                                             \
    do {                                                                                               \
        esp_err_t error = (call);                                                                      \
        if (error != ESP_OK)                                                                           \
            return error;                                                                              \
    } while (0)

static esp_lcd_panel_handle_t panel;
static SemaphoreHandle_t stripe_done;
static i2c_master_dev_handle_t keyboard;
static ns_key_state_t key_state;

static bool stripe_complete(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *data,
                            void *ctx) {
    (void)io;
    (void)data;
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)ctx, &wake);
    return wake == pdTRUE;
}

esp_err_t display_init(void) {
    RETURN_ERROR(gpio_set_direction(GPIO_NUM_38, GPIO_MODE_OUTPUT));
    RETURN_ERROR(gpio_set_level(GPIO_NUM_38, 0));
    const spi_bus_config_t bus = {
        .mosi_io_num = 35,
        .miso_io_num = -1,
        .sclk_io_num = 36,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = SCREEN_W * STRIPE_H * 2,
    };
    RETURN_ERROR(spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO));
    const esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = 37,
        .dc_gpio_num = 34,
        .spi_mode = 0,
        .pclk_hz = 20000000,
        .trans_queue_depth = 1,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    esp_lcd_panel_io_handle_t io;
    RETURN_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI3_HOST, &io_cfg, &io));
    stripe_done = xSemaphoreCreateBinary();
    if (!stripe_done)
        return ESP_ERR_NO_MEM;
    const esp_lcd_panel_io_callbacks_t callbacks = {.on_color_trans_done = stripe_complete};
    RETURN_ERROR(esp_lcd_panel_io_register_event_callbacks(io, &callbacks, stripe_done));
    const esp_lcd_panel_dev_config_t cfg = {
        .reset_gpio_num = 33,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .data_endian = LCD_RGB_DATA_ENDIAN_LITTLE,
        .bits_per_pixel = 16,
    };
    RETURN_ERROR(esp_lcd_new_panel_st7789(io, &cfg, &panel));
    RETURN_ERROR(esp_lcd_panel_reset(panel));
    RETURN_ERROR(esp_lcd_panel_init(panel));
    RETURN_ERROR(esp_lcd_panel_swap_xy(panel, true));
    RETURN_ERROR(esp_lcd_panel_mirror(panel, true, false));
    RETURN_ERROR(esp_lcd_panel_set_gap(panel, 40, 53));
    RETURN_ERROR(esp_lcd_panel_invert_color(panel, true));
    return esp_lcd_panel_disp_on_off(panel, true);
}

esp_err_t display_stripe(int y, const uint16_t *pixels) {
    RETURN_ERROR(esp_lcd_panel_draw_bitmap(panel, 0, y, SCREEN_W, y + STRIPE_H, pixels));
    if (xSemaphoreTake(stripe_done, pdMS_TO_TICKS(1000)) != pdTRUE)
        return ESP_ERR_TIMEOUT;
    if (y + STRIPE_H == SCREEN_H)
        return gpio_set_level(GPIO_NUM_38, 1);
    return ESP_OK;
}

esp_err_t display_blackout(void) {
    return gpio_set_level(GPIO_NUM_38, 0);
}

static esp_err_t key_write(uint8_t reg, uint8_t value) {
    const uint8_t data[] = {reg, value};
    return i2c_master_transmit(keyboard, data, sizeof data, 20);
}

static esp_err_t key_read(uint8_t reg, uint8_t *value) {
    return i2c_master_transmit_receive(keyboard, &reg, 1, value, 1, 20);
}

esp_err_t keyboard_init(void) {
    key_state = (ns_key_state_t){0};
    const i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_1,
        .sda_io_num = 8,
        .scl_io_num = 9,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    const i2c_device_config_t device = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x34,
        .scl_speed_hz = 400000,
    };
    i2c_master_bus_handle_t bus;
    RETURN_ERROR(i2c_new_master_bus(&cfg, &bus));
    RETURN_ERROR(i2c_master_probe(bus, device.device_address, 30));
    RETURN_ERROR(i2c_master_bus_add_device(bus, &device, &keyboard));
    const uint8_t keyboard_config[][2] = {
        {0x01, 0x00}, {0x23, 0x00}, {0x24, 0x00}, {0x25, 0x00}, {0x20, 0xff},
        {0x21, 0xff}, {0x22, 0xff}, {0x26, 0x00}, {0x27, 0x00}, {0x28, 0x00},
        {0x1d, 0x7f}, {0x1e, 0xff}, {0x1f, 0x00},
    };
    for (size_t i = 0; i < sizeof keyboard_config / sizeof keyboard_config[0]; ++i) {
        RETURN_ERROR(key_write(keyboard_config[i][0], keyboard_config[i][1]));
    }
    for (int i = 0; i < 10; ++i) {
        uint8_t raw;
        RETURN_ERROR(key_read(0x04, &raw));
        if (!raw)
            break;
    }
    RETURN_ERROR(key_write(0x02, 0x1f));
    return key_write(0x01, 0x01);
}

static volatile uint8_t last_raw_event;
static volatile deck_key_t last_decoded;
static uint8_t key_history[16];
static volatile unsigned key_history_count;

unsigned keyboard_recent(uint8_t *out, unsigned max) {
    if (!out || !max)
        return 0;
    const unsigned total = key_history_count < 16 ? key_history_count : 16;
    const unsigned want = total < max ? total : max;
    for (unsigned i = 0; i < want; ++i)
        out[i] = key_history[(key_history_count - want + i) % 16];
    return want;
}

unsigned keyboard_event_count(void) {
    return key_history_count;
}

uint8_t keyboard_last_event(void) {
    return last_raw_event;
}
deck_key_t keyboard_last_key(void) {
    return last_decoded;
}

int keyboard_next(void) {
    uint8_t count;
    if (!keyboard || key_read(0x03, &count) != ESP_OK)
        return KEY_NONE;
    count &= 0x0f;
    while (count) {
        uint8_t raw;
        if (key_read(0x04, &raw) != ESP_OK)
            return KEY_NONE;
        if (--count == 0)
            (void)key_write(0x02, 0x01);
        last_raw_event = raw;
        key_history[key_history_count % 16] = raw;
        ++key_history_count;
        ns_keyev_t ev;
        if (!ns_key_decode(&key_state, raw, &ev))
            continue;
        if (!ev.pressed) {
            if (raw == 0x36)
                return -NS_KEY_LEFT;
            if (raw == 0x40)
                return -NS_KEY_RIGHT;
            continue;
        }
        deck_key_t key = (deck_key_t)(ev.fn && ev.ch == 120 ? 127 : ev.ch);
        if (key != KEY_NONE) {
            last_decoded = key;
            return key;
        }
    }
    return KEY_NONE;
}

esp_err_t board_sd_mount(void) {
    static bool spi_ready;
    const spi_bus_config_t bus = {
        .mosi_io_num = 14,
        .miso_io_num = 39,
        .sclk_io_num = 40,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };
    if (!spi_ready) {
        /* Another driver (e.g. the sub-GHz radio) may have brought SPI2 up
         * first; that is not an error, we simply share the bus. */
        esp_err_t bus_result = spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
        if (bus_result != ESP_OK && bus_result != ESP_ERR_INVALID_STATE)
            return bus_result;
        spi_ready = true;
    }
    const sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    sdspi_device_config_t device = SDSPI_DEVICE_CONFIG_DEFAULT();
    device.host_id = SPI2_HOST;
    device.gpio_cs = GPIO_NUM_12;
    const esp_vfs_fat_sdmmc_mount_config_t config = {.max_files = 9};
    sdmmc_card_t *card;
    return esp_vfs_fat_sdspi_mount("/sd", &host, &device, &config, &card);
}
