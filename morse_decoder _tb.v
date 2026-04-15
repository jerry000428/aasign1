`timescale 1ns / 1ps

module morse_decoder_tb ();

    reg clk_in;
    reg enable;
    
    // Input
    reg [1:0] in_vec;
    
    // Output
    wire clk_out;
    wire [2:0] letter;
    wire [2:0] state_probe;

    initial begin
        clk_in = 1'b0;
        enable = 1'b0;
        in_vec = 2'b00;

        // Enable
        #10 enable = 1'b1;

        // Blank
        #10 in_vec = 2'b00;

        // E (DOT -> GAP)
        #10 in_vec = 2'b01;
        #10 in_vec = 2'b00;

        // T (DASH -> GAP)
        #10 in_vec = 2'b10;
        #10 in_vec = 2'b00;

        // I (DOT -> DOT -> GAP)
        #10 in_vec = 2'b01;
        #10 in_vec = 2'b01;
        #10 in_vec = 2'b00;

        // A (DOT -> DASH -> GAP)
        #10 in_vec = 2'b01;
        #10 in_vec = 2'b10;
        #10 in_vec = 2'b00;

        // N (DASH -> DOT -> GAP)
        #10 in_vec = 2'b10;
        #10 in_vec = 2'b01;
        #10 in_vec = 2'b00;

        // M (DASH -> DASH -> GAP)
        #10 in_vec = 2'b10;
        #10 in_vec = 2'b10;
        #10 in_vec = 2'b00;

        // Disable
        #10 enable = 1'b0;
        #20 $stop;
    end

    always #5 clk_in = ~clk_in;

    morse_decoder # () m1 (
        .clk_in(clk_in),
        .enable(enable),
        // Input
        .in_vec(in_vec),
        // Finish flag
        .clk_out(clk_out),
        .letter(letter),
        .state_probe(state_probe)
    );

endmodule