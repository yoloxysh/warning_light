#ifndef PSDK_APP_H
#define PSDK_APP_H

#ifdef __cplusplus
extern "C" {
#endif

void PsdkApp_InitTask(void *argument);
void RGB_LED_Task(void *argument);

#ifdef __cplusplus
}
#endif

#endif // PSDK_APP_H
