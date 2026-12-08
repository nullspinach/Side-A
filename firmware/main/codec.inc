static esp_err_t codec_write(uint8_t reg, uint8_t value) {
    const uint8_t message[] = {reg, value};
    return i2c_master_transmit(codec, message, sizeof message, 30);
}

static esp_err_t codec_init(void) {
    /*
     * ADV schematic sheet 3 and the verified Cardputer ADV pinout: no MCLK pin.
     * Clock the part from 64 BCLK periods per stereo frame, multiplied by four.
     * Matches the original Nexus register set and Espressif's ES8311 coefficients.
     * HP_DET controls the stock amplifier electrically and is not a CPU input.
     */
    esp_err_t error = codec_write(0x00, 0x1f);
    if (error != ESP_OK)
        return error;
    vTaskDelay(pdMS_TO_TICKS(20));
    static const uint8_t registers[][2] = {
        {0x00, 0x00}, {0x00, 0x80}, // Codec reset, then power-on as I2S slave.
        {0x01, 0xbf}, {0x02, 0x10}, // All clocks, SYSCLK from BCLK x4.
        {0x03, 0x10}, {0x04, 0x10}, {0x05, 0x00}, {0x06, 0x03},
        {0x07, 0x00}, {0x08, 0xff}, {0x09, 0x10}, {0x0a, 0x10}, // 32-bit Philips SDPIN and SDPOUT.
        {0x0d, 0x01}, {0x0e, 0x02}, {0x12, 0x00}, {0x13, 0x10},
        {0x14, 0x10}, {0x17, 0xbf}, {0x1c, 0x6a}, // Differential analog mic.
        {0x31, 0x60}, {0x32, 0xbf}, {0x37, 0x08}, // DAC stays muted until playback.
    };
    for (size_t i = 0; i < sizeof registers / sizeof registers[0]; ++i) {
        error = codec_write(registers[i][0], registers[i][1]);
        if (error != ESP_OK)
            return error;
    }
    return ESP_OK;
}

static esp_err_t i2s_init(void) {
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    chan.dma_desc_num = DMA_BLOCKS;
    chan.dma_frame_num = BLOCK_FRAMES;
    chan.auto_clear_after_cb = true;
    esp_err_t error = i2s_new_channel(&chan, &tx_channel, NULL);
    if (error != ESP_OK)
        return error;
    const i2s_std_config_t config = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(PCM_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg =
            {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = GPIO_NUM_41,
                .ws = GPIO_NUM_43,
                .dout = GPIO_NUM_42,
                .din = GPIO_NUM_46,
            },
    };
    error = i2s_channel_init_std_mode(tx_channel, &config);
    if (error != ESP_OK)
        return error;
    const i2s_event_callbacks_t cb = {.on_sent = on_dma, .on_send_q_ovf = tx_overflow};
    error = i2s_channel_register_event_callback(tx_channel, &cb, NULL);
    return error;
}
