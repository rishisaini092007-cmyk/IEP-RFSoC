#include <iostream> // for input output display
#include <cmath> // for sine wave
#include <hls_stream.h> // To include HLS stream interface
#include <ap_axi_sdata.h> // to include data related signals

#define TAPS 27 // Number of Filter Taps
#define N 4000 // No of input samples

typedef ap_axis<32, 0, 0, 0> axis_t; // 32-bit data and ignore other signals

// Define the function as it will be called in the testbench
void fir_hls(hls::stream<axis_t> &in_stream, hls::stream<axis_t> &out_stream);

int main() {
    const double PI = 3.14159265358979323846;
    const int coeffs[TAPS] = {
        21, 11, -11, -19, -14, 20, 36, 16, -43, -70, -18, 128, 281, 351,
        281, 128, -18, -70, -43, 16, 36, 20, -14, -19, -11, 11, 21
    };

    // Testbench will need to provide stream input to FIR
    // IP and accept stream output from FIR IP
    hls::stream<axis_t> in_stream, out_stream;
    int samples[N];
    for (int n = 0; n < N; n++) {
        double t = (double)n / 200e6; // time index
        // Generate the input sample consisting of two sine waves
        samples[n] = (int)(10000.0*cos(2.0*PI*10e6*t)
                         + 10000.0*cos(2.0*PI*90e6*t));
        // Create AXI packet for handshake
        axis_t pkt;
        pkt.data = samples[n];
        pkt.keep = 0xF;
        pkt.strb = 0xF;
        pkt.last = (n == N - 1) ? 1 : 0;
        in_stream.write(pkt);
    }

    fir_hls(in_stream, out_stream); // Call the IP

    // Verify the output with expected output
    int errors = 0;
    for (int n = 0; n < N; n++) {
        int expected = 0;
        for (int k = 0; k < TAPS; k++) {
            if (n - k >= 0)
                expected += coeffs[k] * samples[n - k];
        }
        axis_t out_pkt = out_stream.read();
        if ((int)out_pkt.data != expected) errors++;
    }

    // Display the final outcome
    std::cout << (errors == 0 ?
        "PASS: All 4000 samples matched." : "FAIL") << std::endl;

    return 0;
}
