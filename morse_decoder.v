`timescale 1ns / 1ps

module morse_decoder(
    // Global input
    input wire clk_in,
    input wire enable,
    // Input
    input wire [1:0] in_vec,
    // Output
    output reg clk_out,
    output reg [2:0] letter,
    // Debug use
    output wire [2:0] state_probe
);

    // Definitions of in_vec[1:0]
    localparam [1:0] GAP  = 2'b00,
                     DOT  = 2'b01,
                     DASH = 2'b10;

    // Definitions of letter [2:0]
    localparam [2:0] BLANK = 3'b000,
                     E = 3'b001,
                     T = 3'b010,
                     I = 3'b011,
                     A = 3'b100,
                     N = 3'b101,
                     M = 3'b110;

    reg [2:0] state;
    assign state_probe = state;

    initial begin
        clk_out = 1'b0;
        state = BLANK; 
        letter = BLANK; 
    end

    always @(posedge clk_in) begin
        if (~enable) begin
            clk_out <= 0;
            state <= BLANK;
        end else begin
            clk_out <= 0;
            case (state)
                BLANK:
                    case (in_vec)
                        DOT: state <= E;
                        DASH: state <= T;
                        GAP: begin clk_out <= 1'b1; state <= BLANK; end
                    endcase
                E:
                    case (in_vec)
                        DOT: state <= I;
                        DASH: state <= A;
                        GAP: begin clk_out <= 1'b1; state <= BLANK; end
                    endcase
                T:
                    case (in_vec)
                        DOT: state <= N;
                        DASH: state <= M;
                        GAP: begin clk_out <= 1'b1; state <= BLANK; end
                    endcase
                
                // 补全的代码：Case I, A, N, M 已经是该树的叶子节点
                // 收到 GAP 时输出脉冲并回到 BLANK 状态
                I, A, N, M:
                    case (in_vec)
                        GAP: begin clk_out <= 1'b1; state <= BLANK; end
                        // 容错处理：若输入继续为 DOT/DASH，则直接重置
                        default: state <= BLANK; 
                    endcase
                    
                default: begin clk_out <= 1'b1; state <= BLANK; end
            endcase
        end
    end

    always @(posedge clk_in) begin
        if (~enable)
            letter <= BLANK;
        else
            letter <= state;
    end

endmodule