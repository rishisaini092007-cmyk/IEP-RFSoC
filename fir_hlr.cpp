#include <hls_stream.h> // To include HLS stream interface
#include <ap_axi_sdata.h> // to include data related signals

#define TAPS 27 // Number of Filter Taps
#define N 4000 // No of input samples

typedef ap_axis<32, 0, 0, 0> axis_t; // 32-bit data and ignore other signals

void fir_hls(hls::stream<axis_t>& in_stream,
             hls::stream<axis_t>& out_stream) {
#pragma HLS INTERFACE axis port=in_stream // input AXI Stream
#pragma HLS INTERFACE axis port=out_stream // output AXI Stream
#pragma HLS INTERFACE ap_ctrl_none port=return // No other interface

    const int coeffs[TAPS] = {
        21, 11, -11, -19, -14, 20, 36, 16, -43,
        -70, -18, 128, 281, 351, 281, 128, -18,
        -70, -43, 16, 36, 20, -14, -19, -11, 11, 21
    };
    int shift_reg[TAPS] = {0};

sample_loop:
    for (int n = 0; n < N; n++) {
        axis_t in_pkt = in_stream.read(); // Read next input sample

        // shift delay line
    shift_loop:
        for (int i = TAPS - 1; i > 0; i--) {
            shift_reg[i] = shift_reg[i - 1]; // shift the data
        }
        shift_reg[0] = in_pkt.data; // New sample is X[0]

        // MAC and output follow
        int acc = 0;
    mac_loop:
        for (int i = 0; i < TAPS; i++) {
            acc += shift_reg[i] * coeffs[i];
        }

        axis_t out_pkt;
        out_pkt.data = acc;
        out_pkt.keep = 0xF; // Ignore for now
        out_pkt.strb = 0xF; // Ignore for now
        out_pkt.last = (n == N - 1) ? 1 : 0; // Generate last signals
        out_stream.write(out_pkt); // Send output over AXI Stream
    }
}
