#pragma once
#include <stdint.h>
#include <stddef.h>

typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define SPI2_HOST 1
#define SPI3_HOST 2
#define SPI_DMA_CH_AUTO 3
#define SPI_TRANS_MODE_DIO (1u << 1)
#define SPI_DEVICE_HALFDUPLEX (1u << 4)

typedef void* spi_device_handle_t;
typedef struct {
  int mosi_io_num;
  int miso_io_num;
  int sclk_io_num;
  int quadwp_io_num;
  int quadhd_io_num;
  int max_transfer_sz;
} spi_bus_config_t;

typedef struct {
  uint8_t mode;
  int clock_speed_hz;
  int spics_io_num;
  int queue_size;
  uint32_t flags;
} spi_device_interface_config_t;

typedef struct {
  uint32_t flags;
  size_t length;
  const void* tx_buffer;
  void* rx_buffer;
} spi_transaction_t;

static inline esp_err_t spi_bus_initialize(int, const spi_bus_config_t*, int) { return ESP_FAIL; }
static inline esp_err_t spi_bus_free(int) { return ESP_OK; }
static inline esp_err_t spi_bus_add_device(int, const spi_device_interface_config_t*, spi_device_handle_t*) { return ESP_FAIL; }
static inline esp_err_t spi_bus_remove_device(spi_device_handle_t) { return ESP_OK; }
static inline esp_err_t spi_device_queue_trans(spi_device_handle_t, spi_transaction_t*, uint32_t) { return ESP_FAIL; }
static inline esp_err_t spi_device_get_trans_result(spi_device_handle_t, spi_transaction_t**, uint32_t) { return ESP_FAIL; }
static inline int spi_get_actual_clock(int apb_hz, int hz, int) { return hz > 0 ? hz : apb_hz / 8; }
