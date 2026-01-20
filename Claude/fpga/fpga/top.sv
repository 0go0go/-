module top
	
	(
	input 			sys_clk,
	input 			rst_n, 			
	output 			PHY_CLK,
	output 			RGMII_GTXCLK,
	output 			RGMII_RST_N, 	
	output [3:0] 	RGMII_TXD, 		
	output reg		RGMII_TXEN,
    input  [15:0]   ad_data,           //adc
	input  [15:0]   ad_data_2,
    output          clk_ad ,
	output          clk_ad_2,
	input  [7:0]  	type_m,
	input  [15:0] 	div_cnt,//上位机传来
	input  [27:0]   div,    //采样频率
	input  [15:0] 	trigger_data,
	input  [1:0]    digi_data,

    //output      [23:0] zhan_data,
    input      [31:0] digital_pin,  //数字信号的频率
    input      [31:0] cnt_gao,
    input      [31:0] cnt_di,
    input      [7:0]  chuang_num,        //窗口的大小

    input      [7:0]  out_cnt_1,
    input      [7:0]  out_cnt_2,
    input      [7:0]  out_cnt_3,
    input      [7:0]  out_cnt_4,
    input      [7:0]  out_cnt_5,
    input      [7:0]  out_cnt_6,
    input      [7:0]  out_cnt_7,
    input      [7:0]  out_cnt_8,
    input      [7:0]  xieyi_cnt
	);
//////////////////// 			    GMII发送子模块 	        /////////////////////////////

wire [7:0] data_digital;
assign data_digital = digi_data;

wire [23:0] div_out;
wire [23:0] cnt_div;

Gowin_MULT_20_4 mul_20_4(
        .dout(div_out), //output [23:0] dout
        .a(div), //input [19:0] a
        .b(div_cnt), //input [3:0] b
        .clk(sys_clk), //input clk
        .ce(1), //input ce
        .reset(~rst_n) //input reset
    );

assign cnt_div = div_out >> 10;

Gowin_PLL_125_25 GMII_pll_m0(
        .clkin(sys_clk), //input  clkin
        .init_clk(sys_clk), //input  init_clk
        .clkout0(RGMII_GTXCLK), //output  clkout0
        .clkout1(PHY_CLK) //output  clkout1
);	

// wire clk_125M;
// Gowin_PLL_125 pll_125(
//         .clkin(sys_clk), //input  clkin
//         .init_clk(sys_clk), //input  init_clk
//         .clkout0(clk_125M) //output  clkout0
// );

	assign clk_ad_2 = RGMII_GTXCLK;
    assign clk_ad = RGMII_GTXCLK;

	parameter BOARD_MAC 	= 48'h03_08_35_01_AE_C2 		;//开发板MAC地址
	parameter BOARD_IP 		= {8'd192,8'd168,8'd0,8'd2}	;//开发板IP地址
	parameter BOARD_PORT	= 16'd5000; 					 //开发板IP地址-端口 
	parameter DES_MAC 		= 48'hff_ff_ff_ff_ff_ff		;//目的MAC地址90:2E:16:D8:12:6E
	parameter DES_IP 		= {8'd192,8'd168,8'd0,8'd3} ;//目的IP地址 10.16.19.227
	parameter DES_PORT		= 16'd6102;					 //目的IP地址-端口 
	parameter DATA_SIZE		= 16'd1040;//


wire [7:0] fifo_data_8;
wire [7:0] fifo_data_8_2;
wire [7:0] fifo_data_digital;
wire      data_en; 
wire      flag;//开始传ad数据的标志位
wire      flag_full;//fifo装满可以开始传输
wire      flag_full_4;//fifo装满可以开始传输
wire  [7:0] ad_8liu;
wire       Almost_Full;
fifo fifo(
    .clk_125Mhz(RGMII_GTXCLK),
    .rst_n(rst_n),
    .ad_data(ad_data),//ad_1
	.ad_data2(ad_data_2),
    .trigger_data(trigger_data),//触发电平数据
    .clk_cnt(cnt_div),     //屏幕的传过来的采样频率
    .trigger_mode(0),//触发模式上升还是下降 1为上升 0为下降
    .fifo_data_8(fifo_data_8),
	.fifo_data_8_2(fifo_data_8_2),
	.fifo_data_digital(fifo_data_digital),
    .data_en(data_en),      //数据是否有效
    .clk(),
    .flag (flag),          //是否输出数据
	.flag_full(flag_full),  //fifo数据传输完成
	.flag_full_4(flag_full_4),
	.data_digital(data_digital),//数字信号
	.Almost_Full(Almost_Full),
    .ad_8liu(ad_8liu),      // 流模式输出
    .xieyi_cnt(xieyi_cnt)
);

wire GMII_TXEN;
wire [7:0] GMII_TXD;
GMII_send #(
	.BOARD_MAC 	(BOARD_MAC  ),//开发板MAC地址
	.BOARD_IP 	(BOARD_IP 	),//开发板IP地址
	.BOARD_PORT (BOARD_PORT ),
	.DES_MAC 	(DES_MAC 	),//目的MAC地址
	.DES_IP 	(DES_IP 	),//目的IP地址
	.DES_PORT 	(DES_PORT 	),
	.DATA_SIZE	(DATA_SIZE	) //数据包长度 50~1500B
	)GMII_send_m0(
	.rst_n 			(rst_n 				),
    .ad_data        (fifo_data_8        ),
	.ad_data_2      (fifo_data_8_2      ),
	.digital_data   (fifo_data_digital  ), 
	.GMII_GTXCLK 	(RGMII_GTXCLK 		),
	.GMII_TXD 		(GMII_TXD 			),
	.GMII_TXEN 		(GMII_TXEN 			),
	.GMII_TXER 		(	 				),
	.flag           (flag               ),
	.type_m         (      type_m        ),
	.flag_full      (flag_full          ),
	.flag_full_4    (flag_full_4        ),
	.trigger_data	(trigger_data),//触发电平
	.pin_data		(cnt_div) ,    //采样频率
	.cnt            (),

    .digital_pin(digital_pin),
    .cnt_gao(cnt_gao),
    .cnt_di(cnt_di),

    .chuang_num(chuang_num),  
    .out_cnt_1(out_cnt_1),
    .out_cnt_2(out_cnt_2),
    .out_cnt_3(out_cnt_3),
    .out_cnt_4(out_cnt_4),
    .out_cnt_5(out_cnt_5),
    .out_cnt_6(out_cnt_6),
    .out_cnt_7(out_cnt_7),
    .out_cnt_8(out_cnt_8),
	.Almost_Full(Almost_Full),
    .ad_8liu(ad_8liu)      // 流模式输出

	);
//////////////////// 			    GMII 2 RGMII	        /////////////////////////////
reg [7:0] GMII_TXD_R;
always@(posedge RGMII_GTXCLK) GMII_TXD_R <= GMII_TXD;

GMII2RGMII GMII2RGMII_m0(
	.clk 		(RGMII_GTXCLK 		),
	.din 		(GMII_TXD_R 		),
	.q 			(RGMII_TXD 			)
	);

reg [2:0] GMII_TXEN_R;
always@(posedge RGMII_GTXCLK) GMII_TXEN_R <= {GMII_TXEN_R[1:0],GMII_TXEN};
always@(posedge RGMII_GTXCLK) RGMII_TXEN <= GMII_TXEN_R[2];

assign RGMII_RST_N = rst_n;

endmodule