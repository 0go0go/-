module spi_4(
	input 			sys_clk,	//50M系统时钟
	input 			sys_rst_n,	//系统复位
	input	[7:0] 	uart_data,	//发送的8位置数据
	input			uart_tx_en,	//发送使能信号
    input   [2:0]   mode,       //spi四种模式   
	output    		sck_shu,     	//时钟线
    output          MOIS        //主机输出从机输入
 //   output reg      cs          //片选
 //   output reg      NSS         //低电平有效 
);
 

reg [2:0] mode_1;
reg [2:0] mode_2;

wire sck_1;
wire MOIS_1;
//spi_2
wire  sck_2;
wire  MOIS_2;

always @(posedge sys_clk or negedge sys_rst_n)begin
if(~sys_rst_n)begin
    mode_1 <= 3'd0;
    mode_2 <= 3'd0;
end
else if((mode==3'd0)||(mode==3'd2))begin
    mode_1 <= 3'd0;
    mode_2 <= 3'd0;
end
else begin
    mode_1 <= 3'd1;
    mode_2 <= 3'd1;
end
end

spi spi(
	.sys_clk(sys_clk),	//50M系统时钟
	.sys_rst_n(sys_rst_n),	//系统复位
	.uart_data(uart_data),	//发送的8位置数据
	.uart_tx_en(uart_tx_en),	//发送使能信号
    .mode(mode_1),
	.sck_shu(sck_1),     	//时钟线
    .MOIS(MOIS_1)     //主机输出从机输入
 //   output reg      NSS         //低电平有效 
);

spi_2 spi_2(
	.sys_clk(sys_clk),	//50M系统时钟
	.sys_rst_n(sys_rst_n),	//系统复位
	.uart_data(uart_data),	//发送的8位置数据
	.uart_tx_en(uart_tx_en),	//发送使能信号
    .mode(mode_2),
	.sck_shu(sck_2),     	//时钟线
    .MOIS(MOIS_2)     //主机输出从机输入
 //   output reg      cs          //片选
 //   output reg      NSS         //低电平有效 
);

assign  sck_shu = ((mode==3'd0)||(mode==3'd1))?sck_1:sck_2;
assign  MOIS    = ((mode==3'd0)||(mode==3'd1))?MOIS_1:MOIS_2;

endmodule


