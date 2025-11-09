#ifndef _TANQUINHO_H
#define _TANQUINHO_H

#include <stdint.h>

void tanquinho_init();
void tanquinho_update();
uint8_t tanquinho_get_state();
uint8_t tanquinho_get_data(uint16_t *mode, uint16_t *water, uint8_t *cap);

#endif //_TANQUINHO_H