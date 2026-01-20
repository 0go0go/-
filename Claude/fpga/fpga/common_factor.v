module common_factor(
input               clk   ,
input               rst_n ,
input   [23:0]      data1 ,
input   [23:0]      data2 ,
output  reg [23:0]  com_data
);

wire [23:0]      data_da   ;
wire [23:0]      data_xiao ;

assign data_da   = (data1>data2)?data1:data2;
assign data_xiao = (data1>data2)?data2:data1;

wire [23:0] data_1;
wire [23:0] data_2;
wire [23:0] data_3;
//第一次求余
Integer_Division_Top_24_24 chu_1(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(data_da), //input [23:0] dividend
		.divisor (data_xiao), //input [23:0] divisor


		.remainder(data_1), //output [23:0] remainder余数
		.quotient() //output [23:0] quotient
	);

//

Integer_Division_Top_24_24 chu_2(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(data_xiao+24'd5), //input [23:0] dividend
		.divisor(data_1), //input [23:0] divisor


		.remainder(data_2), //output [23:0] remainder余数
		.quotient() //output [23:0] quotient
	);

Integer_Division_Top_24_24 chu_3(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(data_1), //input [23:0] dividend
		.divisor(data_2), //input [23:0] divisor


		.remainder(data_3), //output [23:0] remainder余数
		.quotient() //output [23:0] quotient
	);

//reg [23:0] com_data;//最大公因数

// wire [23:0] cha_1;
// wire [23:0] cha_2;
// wire [23:0] cha_3;

// assign cha_1 = data_xiao - data_1;
// assign cha_2 = data_1 - data_2;
// assign cha_3 = data_2 - data_3;

//通过余数计算
always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
com_data <= 0;
end
else begin
        // 增加了阈值判断，避免因数据微小波动导致误判
        if (data_1 < 24'd20 ) begin  // 假设小于10视为无效值
            com_data <= data_xiao;
        end
        else if (data_2 < 24'd20) begin
            com_data <= data_1;
        end
        else if (data_3 < 24'd20) begin
            com_data <= data_2;
        end
    end
end
endmodule


