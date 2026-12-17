/* Classic ESP32 (rev0-rev3) mask ROM helper addresses */
PROVIDE( ets_printf       = 0x40007d54 );
PROVIDE( ets_delay_us     = 0x40008534 );
PROVIDE( SPIEraseSector   = 0x40062ccc );
PROVIDE( SPIWrite         = 0x40062d50 );
PROVIDE( SPIRead          = 0x40062e60 );
PROVIDE( software_reset   = 0x4000824c );
PROVIDE( rom_i2c_writeReg = 0x400041a4 );
PROVIDE( ets_update_cpu_frequency_rom = 0x40008550 );
