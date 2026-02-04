#ifndef __MYDEBUG_H
#define __MYDEBUG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>  // IWYU pragma: keep

#include "main.h"  // IWYU pragma: keep

void UartSTDIOInit(USART_TypeDef *Instance);

#ifdef __cplusplus
}
#endif

#endif /* __MYDEBUG_H */
