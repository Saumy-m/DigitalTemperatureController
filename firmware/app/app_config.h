/* Pins, priorities, timing and control limits. */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*
 * Pins (STM32F4 Discovery)
 *  PA0         user button (EXTI0)
 *  PA2 / PA3   USART2 TX / RX, 115200 8N1
 *  PB6 / PB9   I2C1 SCL / SDA -> BMP180
 *  PB12        SPI2 chip select -> MAX31855
 *  PB13/14/15  SPI2 SCK / MISO / MOSI
 *  PD12        heater output (green LED)
 *  PD13        at setpoint (orange LED)
 *  PD14        fault (red LED)
 *  PD15        heartbeat (blue LED)
 */
#define LED_PORT          GPIOD
#define PIN_HEATER        12
#define PIN_LED_AT_SP     13
#define PIN_LED_ALARM     14
#define PIN_LED_HEARTBEAT 15

#define MAX31855_CS_PORT  GPIOB
#define MAX31855_CS_PIN   12

#define UART_BAUD         115200U

/* NVIC priorities: must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5). */
#define IRQ_PRIO_UART     6
#define IRQ_PRIO_BUTTON   7

/* Task priorities (higher = more urgent) and stack sizes in words. */
#define PRIO_HEATER       4
#define PRIO_CONTROL      3
#define PRIO_SENSOR       3
#define PRIO_TELEMETRY    2
#define PRIO_CLI          1

#define STACK_HEATER      256
#define STACK_CONTROL     512
#define STACK_SENSOR      512
#define STACK_TELEMETRY   512
#define STACK_CLI         640

/* Timing */
#define SENSOR_PERIOD_MS        250U
#define HEATER_WINDOW_MS        1000U
#define HEARTBEAT_PERIOD_MS     500U
#define TELEMETRY_DECIMATION    4U      /* print every 4th sample (1 Hz) */

/* Control */
#define DEFAULT_SETPOINT_C      60.0f
#define SETPOINT_MIN_C          0.0f
#define SETPOINT_MAX_C          110.0f
#define OVERTEMP_LIMIT_C        120.0f
#define AT_SETPOINT_BAND_C      1.0f
#define SENSOR_FAIL_LIMIT       3       /* consecutive bad reads before a fault */

/* Tuned for the simulated heater plate; re-tune on real hardware. */
#define PID_DEFAULT_KP          10.0f
#define PID_DEFAULT_KI          0.5f
#define PID_DEFAULT_KD          5.0f

/* Task notification bits for the control task */
#define NOTIFY_BUTTON           (1UL << 0)

#endif /* APP_CONFIG_H */
