module control(
input clk,
input rst_n,
//input uart_tx,
input  uart_rxd,
output uart_txd,
input [4:0] mode_1,
//input  key_in,
//IIc

output    reg  data1_1,
output    reg  data1_2

);

//第一问

wire [7:0] uart_data;
wire uart_en;
wire SCL;
wire SDA;
wire sck;
wire MOIS;

uart uart(
	.sys_clk(clk),	//系统时钟
	.sys_rst_n(rst_n),	//系统复位
    .uart_en(uart_en),
	.uart_rxd(uart_rxd),	//接收端口
	.uart_txd(uart_txd),	//发送端口
    .uart_data(uart_data)
);

spi_4 spi_4(
	.sys_clk(clk),	//50M系统时钟
	.sys_rst_n(rst_n),	//系统复位
	.uart_data(uart_data),	//发送的8位置数据
	.uart_tx_en(uart_en),	//发送使能信号
    .mode(mode_1),
	.sck_shu(sck),     	//时钟线
    .MOIS(MOIS)     //主机输出从机输入
 //   output reg      NSS         //低电平有效 
);

//IIc
I2C I2C(
	.sys_clk(clk),	//50M系统时钟
	.sys_rst_n(rst_n),	//系统复位
	.uart_data(uart_data),	//发送的8位置数据
	.uart_tx_en(uart_en),	//发送使能信号
	.SCL(SCL),     	//空闲默认高电平
    .SDA(SDA)        //空闲默认高电平
);



always @(posedge clk or  negedge rst_n)begin
if(~rst_n)begin
   data1_1  <=0;
   data1_2  <=0;
end
else  case(mode_1)
    5'd0:begin
          data1_1 <= sck;  
          data1_2 <= MOIS;  
        end

    5'd1:begin
          data1_1 <= sck;  
          data1_2 <= MOIS;  
        end

    5'd2:begin
          data1_1 <= sck;  
          data1_2 <= MOIS;  
        end

    5'd3:begin
          data1_1 <= sck;  
          data1_2 <= MOIS;  
        end

    5'd4:begin
          data1_1 <= uart_txd; 
          data1_2 <= 0;
        end

    5'd5:begin
          data1_1 <= SCL;  
          data1_2 <= SDA;  
        end
   
endcase
end




endmodule