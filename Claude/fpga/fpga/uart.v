module uart(
	input 	sys_clk,	//系统时钟
	input 	sys_rst_n,	//系统复位
    output  uart_en,
	input 	uart_rxd,	//接收端口
	output 	uart_txd,	//发送端口
	output  [7:0] uart_data
 
);
parameter	UART_BPS=115200;			//波特率
parameter	CLK_FREQ=50_000_000;	//系统频率50M	
 
wire uart_en_w;
wire [7:0] uart_data_w; 
 
parameter	data=8'h0a	;	

assign uart_data = uart_data_w;
assign uart_en   = uart_en_w;
//例化发送模块
uart_tx#(
	.BPS		    (UART_BPS),
	.SYS_CLK_FRE	(CLK_FREQ))
u_uart_tx(
	.sys_clk		(sys_clk),
	.sys_rst_n	    (sys_rst_n),
	.uart_tx_en		(uart_en_w),
	.uart_data	    (uart_data_w),	
	.uart_txd	    (uart_txd),
	.tx_flag        ()
);
//例化接收模块
uart_rx #(
	.BPS				(UART_BPS),
	.SYS_CLK_FRE		(CLK_FREQ))
u_uart_rx(
	.sys_clk			(sys_clk),
	.sys_rst_n		    (sys_rst_n),
	
	.uart_rxd		    (uart_rxd),	
	.uart_rx_done	    (uart_en_w),
	.uart_rx_data	    (uart_data_w)
);
 
/* ila_0 ila_9 (
	.clk(sys_clk), // input wire clk


	.probe0(uart_rxd), // input wire [0:0]  probe0  
	.probe1(uart_data_w), // input wire [7:0]  probe1 
	.probe2(uart_txd), // input wire [0:0]  probe2 
	.probe3(uart_data_w) // input wire [7:0]  probe3
);*/
 


endmodule
