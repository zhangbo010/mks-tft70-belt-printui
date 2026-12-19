#ifndef SIM_TIME_TICK_H
#define SIM_TIME_TICK_H
#ifdef __cplusplus
extern "C" {
#endif
unsigned int getTick(void);
unsigned int getTickDiff(unsigned int lastTick, unsigned int curTick);
#ifdef __cplusplus
}
#endif
#endif
