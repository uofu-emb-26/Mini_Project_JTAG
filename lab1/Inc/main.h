#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

void HAL_RCC_GPIOC_CLK_Enable();
void configButton();

#endif /* __MAIN_H */
