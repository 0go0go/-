`timescale 1ns / 1ps

module dds_jia(
input            clk,
input            clk_125Mhz,
input            rst_n,

input [32:0]   pinlv,//波形的频率
input [15:0]   da_data_1,
input [15:0]   da_data_2,
input [15:0]   da_data_3,
input [15:0]   da_data_4,
input [15:0]   da_data_5,
input [15:0]   da_data_6,
input [15:0]   da_data_7,
input [15:0]   da_data_8,
input [15:0]   da_data_9,
input [15:0]   da_data_10,

output  [15:0]   data_16

//output           da_clk         //da的时钟
    );


//wire clk_125Mhz;




wire    da_clk;
assign  da_clk      =   clk_125Mhz  ;

wire [15:0]   data_da   [0:9]      ;  //da的数据
wire [29:0]   F_word    [0:9]      ;  //da的F_word
reg  [17:0]   pin       [0:9]      ;  //da的频率
reg  [17:0]   pin_word             ;  //基波的F_word
reg  [16:0]    data_fen  [0:9]      ;  //谐波所占的分量
wire [31:0]   data_da_1 [0:9]      ;  //乘了谐波分量后da的数据
wire [31:0]   data_jia             ;  //相加后的data

//pin


//这里取得前16位，相当于除了16位 //问题：那边最大为255

//相加
assign data_jia = data_da_1[0] + data_da_1[1] + data_da_1[2] +
data_da_1[3] + data_da_1[4] + data_da_1[5] + data_da_1[6] + 
data_da_1[7] + data_da_1[8] + data_da_1[9]; 

//取前16位
assign data_16 = data_jia[31:16];



//data_fen谐波分量
always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    data_fen[0] <= da_data_1;
    data_fen[1] <= da_data_2;
    data_fen[2] <= da_data_3;
    data_fen[3] <= da_data_4;
    data_fen[4] <= da_data_5;
    data_fen[5] <= da_data_6;
    data_fen[6] <= da_data_7;
    data_fen[7] <= da_data_8;
    data_fen[8] <= da_data_9;
    data_fen[9] <= da_data_10;
end
else begin
    data_fen[0] <= da_data_1;
    data_fen[1] <= da_data_2;
    data_fen[2] <= da_data_3;
    data_fen[3] <= da_data_4;
    data_fen[4] <= da_data_5;
    data_fen[5] <= da_data_6;
    data_fen[6] <= da_data_7;
    data_fen[7] <= da_data_8;
    data_fen[8] <= da_data_9;
    data_fen[9] <= da_data_10;

end
end

//使用以为相加的方法实现乘法
always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    pin[0] <= 0;
    pin[1] <= 0;
    pin[2] <= 0;
    pin[3] <= 0;
    pin[4] <= 0;
    pin[5] <= 0;
    pin[6] <= 0;
    pin[7] <= 0;
    pin[8] <= 0;
    pin[9] <= 0;
    pin_word <= pinlv;
end
else begin
    pin_word <= pinlv;
    pin[0] <= pin_word;
    pin[1] <= pin_word<<1;
    pin[2] <= (pin_word<<1)+pin_word;
    pin[3] <= pin_word<<2;
    pin[4] <= (pin_word<<2)+pin_word;
    pin[5] <= (pin_word<<2)+(pin_word<<1);
    pin[6] <= (pin_word<<2)+(pin_word<<1)+pin_word;
    pin[7] <= pin_word<<3;
    pin[8] <= (pin_word<<3)+pin_word;
    pin[9] <= (pin_word<<3)+(pin_word<<1);
end
end




//根据pin生成F_word
genvar j;
generate
    for (j = 0; j<10 ; j = j+1 )
    begin: multLoop
          
        Gowin_MULT_12_18 mul_12_18(
        .dout(F_word[j]), //output [29:0] dout
        .a(pin[j]), //input [17:0] a
        .b(12'd3436), //input [11:0] b  ////步进为100HZ
        .clk(clk_125Mhz), //input clk
        .ce(1'd1), //input ce
        .reset(~rst_n) //input reset
    );

        Gowin_MULT_16_16 mul_16_16(
        .dout(data_da_1[j]), //output [23:0] dout
        .a(data_da[j]), //input [15:0] a
        .b(data_fen[j]), //input [16:0] b
        .clk(clk_125Mhz), //input clk
        .ce(1'd1), //input ce
        .reset(~rst_n) //input reset

    );


    end
endgenerate


//根据F_word生成data_da
genvar i;
generate
    for (i = 0; i<10 ; i = i+1 )
    begin: ddsLoop
         
        dds_top dds_sin(
        .clk(da_clk),
        .rst_n(rst_n),
        .F_word(F_word[i]),           //频率
        .dac_data(data_da[i])
        );


    end
endgenerate


endmodule
