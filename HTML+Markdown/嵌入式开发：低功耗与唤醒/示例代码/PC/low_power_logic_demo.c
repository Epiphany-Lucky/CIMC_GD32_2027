#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/*
 * PC 端验证示例：
 * 1. 验证 LXTAL / 16 = 2048 Hz 时 RTC Wakeup 计数是否为 N - 1；
 * 2. 验证 16 位 RTC Wakeup 计数器的上限处理；
 * 3. 验证三种低功耗模式的“进入 -> 唤醒 -> 返回/复位”状态差异。
 *
 * 这个文件不访问 GD32 寄存器，所以可以在电脑上直接编译运行。
 * 它不能替代真实芯片上的电流、WFI 和 PA0 唤醒测试。
 */

#define LOW_POWER_RTC_HZ       2048U
#define LOW_POWER_RTC_MAX      0xFFFFU

typedef enum
{
    DEMO_MODE_SLEEP = 1,
    DEMO_MODE_DEEP_SLEEP = 2,
    DEMO_MODE_STANDBY = 3
} demo_power_mode_t;

typedef enum
{
    DEMO_RUNNING,
    DEMO_SLEEPING,
    DEMO_RESUMED,
    DEMO_RESET_BOOT
} demo_runtime_state_t;

static bool demo_rtc_wakeup_ticks(uint16_t rtc_seconds,
                                  uint16_t *wakeup_ticks)
{
    uint32_t ticks;

    if ((rtc_seconds == 0U) || (wakeup_ticks == NULL))
        return false;

    ticks = ((uint32_t)rtc_seconds * LOW_POWER_RTC_HZ) - 1U;
    if (ticks > LOW_POWER_RTC_MAX)
        ticks = LOW_POWER_RTC_MAX;

    *wakeup_ticks = (uint16_t)ticks;
    return true;
}

static demo_runtime_state_t demo_run_mode(demo_power_mode_t mode)
{
    demo_runtime_state_t state = DEMO_RUNNING;

    state = DEMO_SLEEPING;

    if (mode == DEMO_MODE_STANDBY)
        state = DEMO_RESET_BOOT;
    else
        state = DEMO_RESUMED;

    return state;
}

static const char *demo_state_name(demo_runtime_state_t state)
{
    switch (state)
    {
    case DEMO_RESUMED:
        return "从 WFI 下一条指令继续";
    case DEMO_RESET_BOOT:
        return "按复位路径重新启动";
    default:
        return "未完成";
    }
}

int main(void)
{
    uint16_t ticks;

    assert(demo_rtc_wakeup_ticks(5U, &ticks));
    assert(ticks == 10239U);
    printf("[PASS] 5 s RTC Wakeup: %u ticks\n", ticks);

    assert(demo_rtc_wakeup_ticks(40U, &ticks));
    assert(ticks == LOW_POWER_RTC_MAX);
    printf("[PASS] 40 s is clamped to 16-bit maximum: %u\n", ticks);

    assert(!demo_rtc_wakeup_ticks(0U, &ticks));
    printf("[PASS] zero-second input is rejected\n");

    assert(demo_run_mode(DEMO_MODE_SLEEP) == DEMO_RESUMED);
    assert(demo_run_mode(DEMO_MODE_DEEP_SLEEP) == DEMO_RESUMED);
    assert(demo_run_mode(DEMO_MODE_STANDBY) == DEMO_RESET_BOOT);
    printf("[PASS] sleep: %s\n", demo_state_name(demo_run_mode(DEMO_MODE_SLEEP)));
    printf("[PASS] deep-sleep: %s\n", demo_state_name(demo_run_mode(DEMO_MODE_DEEP_SLEEP)));
    printf("[PASS] standby: %s\n", demo_state_name(demo_run_mode(DEMO_MODE_STANDBY)));

    puts("LOW POWER LOGIC DEMO: PASS");
    return 0;
}
