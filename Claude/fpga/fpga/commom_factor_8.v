module common_factor_8(
input               clk  ,
input               rst_n,
input   [23:0]      cnt_1,  
input   [23:0]      cnt_2, 
input   [23:0]      cnt_3,
input   [23:0]      cnt_4,
input   [23:0]      cnt_5,
input   [23:0]      cnt_6,
input   [23:0]      cnt_7,
input   [23:0]      cnt_8,
output  [23:0]      com_data
);


wire [23:0] com_1;
wire [23:0] com_2;
wire [23:0] com_3;
wire [23:0] com_4;
wire [23:0] com_5;
wire [23:0] com_6;
wire [23:0] com_7;
//wire [23:0] com_6;

common_factor com_fac1(
. clk(clk),
. rst_n(rst_n),
. data1(cnt_1),
. data2(cnt_2),
. com_data(com_1)
);

common_factor com_fac2(
. clk(clk),
. rst_n(rst_n),
. data1(cnt_3),
. data2(cnt_4),
. com_data(com_2)
);

common_factor com_fac3(
. clk(clk),
. rst_n(rst_n),
. data1(cnt_5),
. data2(cnt_6),
. com_data(com_3)
);


common_factor com_fac4(
. clk(clk),
. rst_n(rst_n),
. data1(cnt_7),
. data2(cnt_8),
. com_data(com_4)
);

common_factor com_fac5(
. clk(clk),
. rst_n(rst_n),
. data1(com_1),
. data2(com_2),
. com_data(com_5)
);

common_factor com_fac6(
. clk(clk),
. rst_n(rst_n),
. data1(com_4),
. data2(com_3),
. com_data(com_6)
);

common_factor com_fac7(
. clk(clk),
. rst_n(rst_n),
. data1(cnt_5),
. data2(cnt_6),
. com_data(com_7)
);

assign  com_data = com_7;

endmodule

