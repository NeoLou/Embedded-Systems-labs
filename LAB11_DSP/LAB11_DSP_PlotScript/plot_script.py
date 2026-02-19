import argparse

import matplotlib.pyplot as plt
import serial


def main(port):

    waveform = None
    fft_mag = None
    fft_mag_max_idx = None
    fs = None

    with serial.Serial(port, 115200, timeout=1) as ser:

        while 1:
            try:
                line = ser.readline().decode("utf-8").strip()
            except UnicodeDecodeError:
                print(f"Line decode error, ignoring..")
                continue

            if len(line) == 0:
                continue

            if line.startswith("WAVEFORM:"):
                if waveform is not None:
                    print(f"Done.")
                    break
                print(f"Received waveform!")
                line = line.replace("WAVEFORM:", "")
                waveform = [float(p) for p in line.split(",")]
            elif line.startswith("FFTMAG:"):
                if waveform is None:
                    print(f"Ignoring fftmag because no waveform has been received yet.")
                    continue
                print(f"Received fftmag!")
                line = line.replace("FFTMAG:", "")
                parts = [float(p) for p in line.split(",")]
                fft_mag_max_idx = parts.pop(0)
                fs = parts.pop(0)
                fft_mag = parts
                print(f"Done.")
                break
            else:
                if len(line) > 20:
                    line = line[:20] + '..'
                print(f"Received non-plottable line, Ignoring: '{line}'")

    print("Plotting.")
    _, [ax1, ax2] = plt.subplots(nrows=2, ncols=1)

    ax1.set_title("Waveform")
    ax1.plot(waveform)

    ax2.set_title("FFT Mag")
    if fft_mag is not None and fft_mag_max_idx is not None and fs is not None and waveform is not None:
        print(len(waveform))
        print(fft_mag_max_idx)
        print(fs)
        # Calculate freq axis and plot:
        fft_mag_x = [(fs*i)/len(waveform) for i in range(len(fft_mag))]
        ax2.loglog(fft_mag_x, fft_mag)

        # Plot maximum:
        f_peak = (fft_mag_max_idx * fs)/len(waveform)
        ylim = ax2.get_ylim()
        ax2.vlines(f_peak, ylim[0], ylim[1],
                   label=f"Peak ({f_peak}Hz)", color="orange")
        ax2.set_xlabel("Frequency [Hz]")
        ax2.set_ylim(*ylim)
        ax2.legend()

    plt.show()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(
        description='DSP Debug Plotter (Philipp Schilk, 2023)',
    )
    parser.add_argument(
        'port', help="Serial port. Usually in the form \'COM?\' on windows and \"/dev/?\" on MacOS/Linux.")
    p = parser.parse_args()

    # try:
    main(p.port)
    # except Exception as e:
    #     print(f"Error: {e}")
    #     print(e.__cause__)
