# 400 MHz - 6 GHz BPSK RF Transceiver

![sys](sys.jpg)

## Zero-IF receiver

Block Diagram ([DSP code](https://github.com/szoftveres/RF_instruments/blob/main/dsp_stm32H7/Src/bpsk_transceiver.c)):

![block_diagram](BPSK_Rx_block_diagram.png)

One of the most common problem with zero-IF receivers is the necessity of DC coupling of the baseband signal all the way from the mixer to the ADC through high-gain IF stages, which turns a small mixer DC offset into a massive DC overload at the ADCs. [This very inspirational artcle](https://s53mv.s56g.net/archive/p024.pdf) describes a zero-IF receiver that has AC-coupled IF stages and subsequent AC-coupled digitizer. The main idea is that as long as the transmitter makes sure that the received baseband I and Q signals have plenty of AC (and almost no DC) content (by [scrambling/whitening](https://en.wikipedia.org/wiki/Scrambler), [Manchester-coding](https://en.wikipedia.org/wiki/Manchester_code), etc..), AC coupling in the receiving IF stages is possible, assuming that the lowest frequencies of the baseband signal are kept well above the AC low cutoff frequency of the IF chain.

The main clock frequency of the receiver is rarely synchronized with the transmitter, therefore a slight carrier offset (and continuous phase shift) persists between the Rx and Tx sides, which needs to be somehow detected and compensated for. The best tool for this is a [Costas-loop](https://en.wikipedia.org/wiki/Costas_loop), which is able track slow carrier phase drift, and fix it by counter-rotating the baseband I and Q signals using an NCO and a complex multiplier/rotator. A basic Costas-loop has two stable states, state change happens due to an *abrupt* phase switch by 180° (BPSK symbol transition) that the NCO is unable to track. Consequently, the preceding IF and RF stages must have sufficiently broad bandwidth.

In this receiver, the ADC sampling rate is 160ksps and the Costas-loop has a phase angle resolution of 22.5° (1/16 of a full circle), therefore it can track up to +/- 10 kHz carrier offset; The MAX2871 PLL can be tuned in 10 kHz steps, so link can be established as long as the receiver is tuned to either of the adjacent frequencies (within 10 kHz) of a transmitter's mismatched carrier.
The IF stages have a low cutoff frequency of ~200 Hz and a max. bandwidth of 1 MHz, which is sufficient to support BPSK operation. The total IF AC gain is ~40 dB.

The integral of the Costas-loop NCO control signal is directly related to the phase angle rotation speed of the incoming carrier, hence it can be direclty used to calculate and display the Tx/Rx carrier offset, in absolute +/- Hz value.

**[-->> RF board schematics <<--](schem.pdf)**

## BPSK Transmitter

Instead of using a conventional RF mixer, a two-way RF switch (Qorvo QPC6324, operated by the MCU) selects between the in-phase and out-of-phase signal of a differential output of the main RF PLL (MAX2871 PLL). For good I/Q balance at the highest carrier frequencies, the differential pair RF PCB traces must be length-matched between the RF source and the RF switch.

This primitive BPSK modulation method was chosen because of its simplicity and availability of cheap parts, as well as due to general unavailability of broadband, low-power- or low LO level upconverting mixers (ADL5375 would be a good candidate, except for its 200mA supply requirment). 

![rfclose](rfclose.jpg)

## DSP Microcontroller

The design of the DSP/MCU board is covered [here](https://github.com/szoftveres/RF_instruments/tree/main/dsp_stm32H7).

![dspboard](https://github.com/szoftveres/RF_instruments/blob/main/dsp_stm32H7/photo.jpg)


