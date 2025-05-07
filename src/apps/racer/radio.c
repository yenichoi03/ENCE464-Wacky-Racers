#include "nrf24.h"
#include "pio.h"
#include "pacer.h"
#include "stdio.h"
#include "delay.h"
#include "panic.h"

nrf24_t* init_radio(spi_cfg_t spi_cfg) {
    pio_config_set(RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);
    nrf = nrf24_init (&nrf24_cfg);

    return
}
