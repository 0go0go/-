module da_control
(
input           clk,
input           clk_125Mhz,
input           rst_n,
input [15:0]    sin_data,
input [15:0]     tri_data,
input [15:0]    pwm_data,
input [15:0]    hui_data,
input           hui_en,
input [9:0]      addr,
input [4:0]      mode,
output [15:0]   dout,
output reg [15:0]    da_data
);

//时钟问题/////////////////   可能会导致数据错误

Gowin_SDPB DPB(
        .dout(dout), //output [15:0] dout
        .clka(clk), //input clka
        .cea(hui_en), //input cea
        .clkb(~clk_125Mhz), //input clkb
        .ceb(1), //input ceb
        .oce(1), //input oce
        .reset(~rst_n), //input reset
        .ada(addr), //input [9:0] ada
        .din(hui_data), //input [15:0] din
        .adb(cnt) //input [9:0] adb
    );

reg  [9:0] cnt;
always @(posedge clk_125Mhz or negedge rst_n)begin
if(~rst_n)begin
    cnt <= 0;
end
else if(cnt == 10'd511)begin
    cnt <= 0;
end
else
    cnt = cnt + 1;
end

always @(posedge clk_125Mhz or negedge rst_n)begin
if(~rst_n)begin
    da_data <= 0;
end
else case (mode) 
    5'd1:da_data<= sin_data;
    5'd3:da_data<= tri_data;
    5'd2:da_data<= pwm_data;
    5'd0:begin
        da_data[7:0]<= 0;
        da_data[15:8]<= dout;
    end
endcase
end




endmodule