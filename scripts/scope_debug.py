#!/usr/bin/env python3
"""
Debug script for Rigol MSO5074 at 192.168.68.131.
  CH1 = DAC CH0 analog output
  CH2 = SDA (I2C data)
  CH3 = SCL (I2C clock)
Run with: python scripts/scope_debug.py
"""
import sys
sys.path.insert(0, ".")

from pymso5000.mso5000 import MSO5000
from labdevices.oscilloscope import OscilloscopeRunMode
import numpy as np

SCOPE_IP = "192.168.68.131"
SCOPE_PORT = 5555

CH_DAC = 0   # CH1: DAC output
CH_SDA = 1   # CH2: SDA
CH_SCL = 2   # CH3: SCL


def measure_frequency_fft(y, x):
    """Estimate dominant frequency from waveform via FFT."""
    n = len(y)
    if n < 2:
        return None
    dt = float(x[1] - x[0]) if len(x) > 1 else 0
    if dt <= 0:
        return None
    y_centered = y - np.mean(y)
    if np.std(y_centered) < 1e-6:
        return None
    fft = np.fft.rfft(y_centered)
    freqs = np.fft.rfftfreq(n, dt)
    idx = np.argmax(np.abs(fft[1:])) + 1
    return abs(freqs[idx])


def estimate_scl_frequency(y, x, threshold=None):
    """Estimate SCL clock frequency from rising-edge intervals."""
    if threshold is None:
        threshold = (np.min(y) + np.max(y)) / 2
    rising = []
    for i in range(1, len(y)):
        if y[i - 1] < threshold <= y[i]:
            rising.append(x[i])
    if len(rising) < 2:
        return None, 0
    intervals = np.diff(rising)
    return 1.0 / np.median(intervals), len(rising)


def channel_summary(name, y):
    return (f"  {name}: mean={np.mean(y):.4f}V, "
            f"range=[{np.min(y):.4f}, {np.max(y):.4f}]V, "
            f"pk-pk={np.max(y)-np.min(y):.4f}V")


def main():
    print(f"Connecting to MSO5074 at {SCOPE_IP}:{SCOPE_PORT}...")
    try:
        with MSO5000(address=SCOPE_IP, port=SCOPE_PORT, useNumpy=True) as mso:
            print(f"Identify: {mso.identify()}")

            # Enable all three channels
            mso.set_channel_enable(CH_DAC, True)
            mso.set_channel_enable(CH_SDA, True)
            mso.set_channel_enable(CH_SCL, True)

            # Timebase: 500 µs/div → 5 ms window (good for ~kHz sine waves)
            mso.set_timebase_scale(500e-6)

            # Vertical scales
            mso.set_channel_scale(CH_DAC, 0.5)   # 0.5 V/div for 0-3.3V DAC output
            mso.set_channel_scale(CH_SDA, 1.0)    # 1 V/div for 3.3V logic
            mso.set_channel_scale(CH_SCL, 1.0)    # 1 V/div for 3.3V logic

            # Trigger on SCL falling edge (start of I2C transaction)
            mso._scpi.scpiCommand(":TRIG:EDGE:SOUR CHAN3")
            mso._scpi.scpiCommand(":TRIG:EDGE:SLOP NEG")
            mso._scpi.scpiCommand(":TRIG:EDGE:LEV 1.5")

            mso.set_run_mode(OscilloscopeRunMode.RUN)

            # Scope built-in frequency measurements
            for ch_name, ch_label in [("CHAN1", "DAC out"), ("CHAN3", "SCL")]:
                raw = mso._scpi.scpiQuery(f":MEAS:FREQ? {ch_name}")
                try:
                    f = float(raw)
                    if f < 1e30:
                        print(f"Scope MEAS:FREQ {ch_label}: {f:.2f} Hz")
                    else:
                        print(f"Scope MEAS:FREQ {ch_label}: no valid measurement")
                except ValueError:
                    print(f"Scope MEAS:FREQ {ch_label} raw: {raw}")

            # Acquire waveforms from all three channels
            data = mso.query_waveform((CH_DAC, CH_SDA, CH_SCL), stats=["mean"])
            x = np.array(data["x"])
            y_dac = np.array(data["y0"])
            y_sda = np.array(data["y1"])
            y_scl = np.array(data["y2"])

            dt = x[1] - x[0]
            print(f"\nAcquisition: {len(x)} samples, dt={dt*1e9:.1f} ns, "
                  f"span={((x[-1]-x[0])*1e6):.1f} µs")

            print(channel_summary("CH1 DAC", y_dac))
            print(channel_summary("CH2 SDA", y_sda))
            print(channel_summary("CH3 SCL", y_scl))

            # DAC output frequency
            freq_dac = measure_frequency_fft(y_dac, x)
            if freq_dac:
                print(f"\nDAC sine frequency (FFT): {freq_dac:.1f} Hz "
                      f"({freq_dac*32:.0f} writes/s with 32 samples)")

            # SCL clock frequency from edge counting
            scl_freq, n_edges = estimate_scl_frequency(y_scl, x)
            if scl_freq:
                print(f"SCL clock frequency (edge): {scl_freq/1e6:.3f} MHz "
                      f"({n_edges} rising edges)")

            # Look for slow vs fast SCL intervals (HS mode signature)
            threshold = (np.min(y_scl) + np.max(y_scl)) / 2
            rising = []
            for i in range(1, len(y_scl)):
                if y_scl[i - 1] < threshold <= y_scl[i]:
                    rising.append(x[i])
            if len(rising) > 2:
                intervals = np.diff(rising) * 1e6  # in µs
                slow = intervals[intervals > 1.0]   # > 1 µs = slow mode
                fast = intervals[intervals <= 1.0]   # ≤ 1 µs = HS mode
                if len(slow) > 0 and len(fast) > 0:
                    print(f"\nI2C HS mode signature detected:")
                    print(f"  Slow clocks (master code): {len(slow)}, "
                          f"median={np.median(slow):.2f} µs "
                          f"(~{1/np.median(slow):.0f} kHz)")
                    print(f"  Fast clocks (HS data):     {len(fast)}, "
                          f"median={np.median(fast)*1000:.0f} ns "
                          f"(~{1/(np.median(fast)):.1f} MHz)")
                elif len(fast) > 0:
                    print(f"\nAll clocks fast: median={np.median(intervals)*1000:.0f} ns")
                elif len(slow) > 0:
                    print(f"\nAll clocks slow: median={np.median(intervals):.2f} µs")

    except Exception as e:
        print(f"Error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

if __name__ == "__main__":
    main()
