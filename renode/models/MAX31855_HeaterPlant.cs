//
// Renode peripheral model: MAX31855 thermocouple converter on SPI, combined
// with a first-order thermal model of a heater plate.
//
//   GPIO 0: chip select (active low)   GPIO 1: heater drive (active high)
//   dT/dt = HeatRate * heaterOn - CoolingCoefficient * (T - Ambient)
//
using System;
using Antmicro.Renode.Core;
using Antmicro.Renode.Logging;
using Antmicro.Renode.Peripherals.Sensor;
using Antmicro.Renode.Peripherals.SPI;
using Antmicro.Renode.Time;

namespace Antmicro.Renode.Peripherals.Sensors
{
    public class MAX31855_HeaterPlant : ISPIPeripheral, IGPIOReceiver, ITemperatureSensor
    {
        public MAX31855_HeaterPlant(IMachine machine)
        {
            this.machine = machine;
            Reset();
        }

        public void Reset()
        {
            temperature = 22.0;
            AmbientTemperature = 22.0;
            HeatRate = 2.5;              // degC/s at full power
            CoolingCoefficient = 0.025;  // 1/s: max rise 100 degC, time constant 40 s
            OpenCircuitFault = false;
            heaterOn = false;
            chipSelected = false;
            byteIndex = 0;
            frame = 0;
            lastUpdate = Now;
        }

        public byte Transmit(byte data)
        {
            // Fallback if CS is not wired: re-latch every 4 bytes.
            if(byteIndex >= 4)
            {
                LatchFrame();
            }
            var value = (byte)(frame >> (8 * (3 - byteIndex)));
            byteIndex++;
            return value;
        }

        public void FinishTransmission()
        {
            byteIndex = 0;
        }

        public void OnGPIO(int number, bool value)
        {
            switch(number)
            {
                case 0:
                    var selected = !value;
                    if(selected && !chipSelected)
                    {
                        LatchFrame();    // falling CS latches a new conversion
                    }
                    chipSelected = selected;
                    break;

                case 1:
                    UpdatePlant();       // integrate with the previous heater state
                    if(heaterOn != value)
                    {
                        this.Log(LogLevel.Debug, "Heater {0} at T={1:F2} C", value ? "ON" : "OFF", temperature);
                    }
                    heaterOn = value;
                    break;

                default:
                    this.Log(LogLevel.Warning, "Unexpected GPIO {0}", number);
                    break;
            }
        }

        public decimal Temperature
        {
            get { UpdatePlant(); return (decimal)temperature; }
            set { UpdatePlant(); temperature = (double)value; }
        }

        public double AmbientTemperature { get; set; }
        public double HeatRate { get; set; }
        public double CoolingCoefficient { get; set; }
        public bool OpenCircuitFault { get; set; }
        public bool HeaterOn => heaterOn;

        private void LatchFrame()
        {
            UpdatePlant();
            byteIndex = 0;

            uint value = 0;
            // D15..D4: internal temperature, 12-bit signed, 0.0625 degC/LSB
            var internalRaw = (int)Math.Round(AmbientTemperature / 0.0625);
            value |= ((uint)internalRaw & 0xFFF) << 4;

            if(OpenCircuitFault)
            {
                value |= 1u << 16;     // FAULT
                value |= 1u << 0;      // OC
            }
            else
            {
                // D31..D18: thermocouple temperature, 14-bit signed, 0.25 degC/LSB
                var tcRaw = (int)Math.Round(temperature / 0.25);
                value |= ((uint)tcRaw & 0x3FFF) << 18;
            }
            frame = value;
        }

        private void UpdatePlant()
        {
            var now = Now;
            var dt = (now - lastUpdate).TotalSeconds;
            lastUpdate = now;
            if(dt <= 0)
            {
                return;
            }
            // Exact solution of the first-order ODE for a constant heater state.
            var steadyState = AmbientTemperature + (heaterOn ? HeatRate / CoolingCoefficient : 0.0);
            temperature = steadyState + (temperature - steadyState) * Math.Exp(-CoolingCoefficient * dt);
        }

        private TimeInterval Now => machine.LocalTimeSource.ElapsedVirtualTime;

        private readonly IMachine machine;
        private double temperature;
        private bool heaterOn;
        private bool chipSelected;
        private int byteIndex;
        private uint frame;
        private TimeInterval lastUpdate;
    }
}
