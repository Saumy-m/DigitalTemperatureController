# STM32 FreeRTOS Sensor Node: Digital Temperature Controller

## Project Summary

1. The project is a digital temperature controller for an STM32F407 (ARM Cortex-M4) microcontroller. It runs in the Renode simulator and shows live telemetry and a command line over UART.
2. It uses a **BMP180** room sensor, connected over **I2C**, to measure and report the current temperature and air pressure of the surroundings.
3. It uses a **MAX31855** thermocouple converter, an external chip rather than an on-board STM32 peripheral, connected over **SPI**. It converts the tiny voltage from a K-type thermocouple on the heater into a digital temperature reading.
4. A **PID controller** uses the heater temperature to decide how much to run the heater, then switches it on and off within a 1-second window to hold a target temperature (60 °C by default).
5. **FreeRTOS** schedules five tasks (sensor, control, heater, telemetry, command line) by priority. Data passes between them through queues, and shared resources (the I2C/SPI buses, UART and settings) are protected with mutexes.
6. Safety and fault handling: if the thermocouple fails or the temperature goes over 120 °C, the heater is switched off and the fault stays latched until cleared. FreeRTOS hooks catch task stack overflows and memory exhaustion, and a HardFault handler records the crash location for debugging.
7. Real-world uses of this kind of controller include 3D printer heated beds, reflow ovens, sous-vide cookers and air fryers.
8. Status: a learning project built with AI-assisted tooling and tested in simulation. Running it on a physical STM32F407G-DISC1 board is the next step.

## Tools Needed

Renode 1.17 or newer (Antmicro), Arm GNU Toolchain (`arm-none-eabi-gcc` and `arm-none-eabi-gdb`), CMake, Ninja and Git. FreeRTOS V11.2.0 is downloaded automatically during the build.

## Steps to Run the Simulation (Windows, PowerShell)

1. Install the tools: run `powershell -ExecutionPolicy Bypass -File scripts\setup_windows.ps1`, or install them yourself:
   ```powershell
   winget install -e --id Arm.GnuArmEmbeddedToolchain
   winget install -e --id Kitware.CMake
   winget install -e --id Ninja-build.Ninja
   winget install -e --id Git.Git
   ```
   For Renode, download `renode-1.17.1.windows-portable.zip` from the [Renode releases page](https://github.com/renode/renode/releases/tag/v1.17.1), extract it to `C:\renode`, and add that folder to your PATH.
2. Close PowerShell, open a new window, and check the tools: `arm-none-eabi-gcc --version`, `cmake --version`, `ninja --version`, `renode --version`.
3. Clone the project:
   ```powershell
   git clone https://github.com/Saumy-m/DigitalTemperatureController.git
   cd DigitalTemperatureController-main
   ```
4. Build the firmware (the first run downloads FreeRTOS):
   ```powershell
   cmake --preset debug
   cmake --build --preset debug
   ```
5. Start the simulation from the project folder:
   ```powershell
   renode renode/sensor_node.resc
   ```
   The Renode Monitor and a UART window open. The temperature climbs to 60 °C in about 30 simulated seconds.
6. Type commands in the UART window, for example `help`, `set 45` (new target temperature), `tasks` (FreeRTOS task list) or `stats`.
7. Optional, debug with GDB: keep Renode running, and in a second window run `arm-none-eabi-gdb build/debug/sensor_node.elf`, then `target remote :3333`, `break main` and `monitor machine Reset`, followed by `continue`.

On Ubuntu 24.04, `./scripts/setup_ubuntu.sh` replaces steps 1 and 2, and the debugger is `gdb-multiarch`.

## Major Real-World Skills Used

1. **Embedded C (C11):** register-level drivers using memory-mapped registers, `volatile` and bit manipulation, with no vendor HAL.
2. **Communication protocols:** I2C (BMP180), SPI (MAX31855) and UART (telemetry and command line).
3. **FreeRTOS:** task priorities, queues, mutexes, interrupt-to-task communication, and stack overflow detection.
4. **Microcontroller fundamentals:** startup code, linker script, clocks, GPIO, and external interrupts (the user button).
5. **Control and safety:** PID control, and fail-safe fault handling for the heater.
6. **Toolchain:** cross-compiling with `arm-none-eabi-gcc`, CMake and Ninja.
7. **Simulation and debugging:** Renode (Antmicro) simulation, including a custom C# model of the sensor and heater plate, plus GDB breakpoints and watchpoints.
8. **Version control:** Git and GitHub.
