`timescale 1ns / 1ps

module dds_top(
    input            clk,
    input            rst_n,
    input   [29:0]   F_word,           //频率
    output  [15:0]   dac_data
    );
         
reg  [31:0]          add_1           ;           //地址
wire [11:0]          add_1_12        ;           //结位

assign  add_1_12    =   add_1[31:20];

Gowin_pROM dds_sin(
        .dout(dac_data), //output [15:0] dout
        .clk(clk), //input clk
        .oce(1'd1), //input oce
        .ce(1'd1), //input ce
        .reset(~rst_n), //input reset
        .ad(add_1_12) //input [15:0] ad
         );


reg [2:0] state;
reg [2:0] cnt;

always@(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    add_1 <= 0;
    state <= 0;
    cnt   <= 0;
end
else case(state)
        3'd0:begin
            if(cnt==3'd4)begin
            state <= 1;
            end
            else
            cnt <= cnt + 1;
        end
        3'd1:begin
            add_1 <= add_1 + F_word;//F_wrod_132'd687195//F_wrod_
        end
endcase
end



 endmodule
            