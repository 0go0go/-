module a_top(
input           clk,
input           rst_n,
input           rgmii_rx_clk,
input  [3:0]    rgmii_rxd,
input           rgmii_rxdv,
input  [15:0]   ad_data, 
input  [15:0]   ad_data_2,
input           digital_data,//基础第二问的输入
output [13:0]   da_data,
output          clk_da,
output          wrt_da,
input  [1:0]    digi_data, //数字信号解调
output          PHY_CLK,
input           data_in,//测量模拟信号的频率
output          eth_reset_n,
output          RGMII_GTXCLK,
//output          RGMII_RST_N,
output  [3:0]   RGMII_TXD,
output          RGMII_TXEN,
output          clk_ad,
output          clk_ad_2, 

output          digi_data_1,
output          digi_data_2,

//uart
input 	        uart_rxd,	//接收端
output 	        uart_txd,	//发送端  

//第一问输出
//input           key_in,
output          data1_1,
output          data1_2

//IIc
//output          SCL,
//output          SDA
);

wire SCL;
wire SDA;

wire [27:0] div;
cepin_top cepin(
    .sys_clk(clk_ad),
    .rst_n(rst_n),
    .in_data(data_in),
    .div(div)
    );



wire [7:0] mode_1;
wire [7:0] xieyi_cnt;
//wire [7:0]data_1;
wire  [7:0]  type_m;
wire  [15:0] cnt_div;
wire  [15:0] trigger_data; 

wire  [7:0]   da_mo  ;      //波形的种类
wire [31:0]   pinlv;//波形的频率
wire [7:0]    duty;//占空比
wire [15:0]   da_data_1;
wire [15:0]   da_data_2;
wire [15:0]   da_data_3;
wire [15:0]   da_data_4;
wire [15:0]   da_data_5;
wire [15:0]   da_data_6;
wire [15:0]   da_data_7;
wire [15:0]   da_data_8;
wire [15:0]   da_data_9;
wire [15:0]   da_data_10;

wire [7:0]    da_hui;       //手绘波形
wire          da_flag;         //开始标志位

wire [7:0]    digital_data_1;
wire [7:0]    digital_wei_1;
wire [31:0]    digital_pin_1; 
wire [7:0]    digital_data_2;
wire [7:0]    digital_wei_2;
wire [31:0]    digital_pin_2;  

wire clk_125Mhz;  
assign clk_125Mhz = clk_ad_2;

wire  [9:0] cnt_num;

wire [23:0] zhan_data;
wire [26:0] digital_pin; 
wire [23:0] cnt_gao;
wire [23:0] cnt_di;
wire [3:0]  chuang_num;
wire [4:0]  out_cnt [0:7];

//第一问
control control_1(
. clk(clk),
. rst_n(rst_n),
. uart_rxd(uart_rxd),
. uart_txd(uart_txd),
. mode_1(mode_1),
. data1_1(data1_1),
. data1_2(data1_2)

);

digital  digital(
    .clk(clk_125Mhz),
    .rst_n(rst_n),
    .dig_data(digital_data),  //数字信号
 //   output  [15:0]   pin,        //pinlv
//    output  [8 :0]   data        //数字信号
    .zhan_data(zhan_data),
    .digital_pin(digital_pin),
    .cnt_gao(cnt_gao),
    .cnt_di(cnt_di),

    .chuang_num(chuang_num),  
    .out_cnt_1(out_cnt[0]),
    .out_cnt_2(out_cnt[1]),
    .out_cnt_3(out_cnt[2]),
    .out_cnt_4(out_cnt[3]),
    .out_cnt_5(out_cnt[4]),
    .out_cnt_6(out_cnt[5]),
    .out_cnt_7(out_cnt[6]),
    .out_cnt_8(out_cnt[7])
    );



//以太网接收
eth_udp_rx_rgmii_test rx(
    .Clk(clk),
    .reset_n(rst_n),
    .rgmii_rx_clk(rgmii_rx_clk),
    .rgmii_rxd(rgmii_rxd),
    .rgmii_rxdv(rgmii_rxdv),
    .eth_reset_n(eth_reset_n), //以太网复位信号
    .uart_tx(),
    .PHY_CLK(PHY_CLK),
    .tx(txuart),
    
    .mode_1(mode_1),
    .xieyi_cnt(xieyi_cnt),
    .type_m(type_m),
    .cnt_div(cnt_div),
    .trigger_data(trigger_data),

    . da_mo     (da_mo     ) ,      //波形的种类
    . pinlv     (pinlv     ) ,//波形的频率
    . duty      (duty      ) ,//占空比
    . da_data_1 (da_data_1 ),
    . da_data_2 (da_data_2 ),
    . da_data_3 (da_data_3 ),
    . da_data_4 (da_data_4 ),
    . da_data_5 (da_data_5 ),
    . da_data_6 (da_data_6 ),
    . da_data_7 (da_data_7 ),
    . da_data_8 (da_data_8 ),
    . da_data_9 (da_data_9 ),
    . da_data_10(da_data_10),
    . cnt_num   (cnt_num   ),
    . da_hui    (da_hui    ),         //手绘波形
    . da_flag   (da_flag   ),     //开始标志位
    .digital_data_1(digital_data_1), //数字信号序列
    .digital_wei_1 (digital_wei_1 ),   //数字信号位数
    .digital_pin_1 (digital_pin_1 ),   //pinlv
    .digital_data_2(digital_data_2), //数字信号序列
    .digital_wei_2 (digital_wei_2 ),   //数字信号位数
    .digital_pin_2 (digital_pin_2 )  //pinlv
   
    );

//以太网发送
top tx
	(
	.sys_clk(clk),
	.rst_n(rst_n), 			
	.PHY_CLK(),
	.RGMII_GTXCLK(RGMII_GTXCLK),
	.RGMII_RST_N(RGMII_RST_N), 	
	.RGMII_TXD(RGMII_TXD), 		
	.RGMII_TXEN(RGMII_TXEN),
    .ad_data(ad_data),           //adc 
    .ad_data_2(ad_data_2),
    .clk_ad (clk_ad),
    .clk_ad_2 (clk_ad_2),
    .type_m(type_m),
    .div_cnt(cnt_div),
    .div(div),
    .trigger_data(trigger_data),
    .digi_data(digi_data),

    .digital_pin(digital_pin),
    .cnt_gao(cnt_gao),
    .cnt_di(cnt_di),

    .chuang_num(chuang_num),  
    .out_cnt_1(out_cnt[0]),
    .out_cnt_2(out_cnt[1]),
    .out_cnt_3(out_cnt[2]),
    .out_cnt_4(out_cnt[3]),
    .out_cnt_5(out_cnt[4]),
    .out_cnt_6(out_cnt[5]),
    .out_cnt_7(out_cnt[6]),
    .out_cnt_8(out_cnt[7]),
    .xieyi_cnt(xieyi_cnt)
	);

assign da_clk = clk_ad_2;

assign clk_da =  clk_ad_2;
assign wrt_da =  clk_ad_2;

wire [15:0] sin_data;
///正弦波
dds_jia da_sin(
    .clk(clk),
    .clk_125Mhz(da_clk),
    .rst_n(rst_n),
    
    .pinlv(pinlv),//波形的频率
    .da_data_1(da_data_1),
    .da_data_2(da_data_2),
    .da_data_3(da_data_3),
    .da_data_4(da_data_4),
    .da_data_5(da_data_5),
    .da_data_6(da_data_6),
    .da_data_7(da_data_7),
    .da_data_8(da_data_8),
    .da_data_9(da_data_9),
    .da_data_10(da_data_10),
    
    .data_16(sin_data)//dac输出

//output           da_clk         //da的时钟
    );    
wire [15:0] pwm_tri_data;
wire [15:0] tri_data;   
wire [15:0] dout;
wire [15:0] da_data_16;
assign da_data = da_data_16[15:2];
da_control da_control(
.clk_125Mhz(clk_125Mhz),
. clk(clk),
. rst_n(rst_n),
. sin_data(sin_data),//正弦
. tri_data(tri_data),//三角
. pwm_data(pwm_tri_data),//pwm
. hui_data(da_hui),//手绘
. hui_en(da_flag),//使能
. addr(cnt_num),//地址
. mode(da_mo),
. dout(dout),
.  da_data(da_data_16)
);


 pwm pwm(
    .clk(clk_125Mhz),
    //.clk_125Mhz(clk_125Mhz),   
    .rst_n(rst_n),
    .pin(pinlv),//频率 设置100为步进           ///这里的位数有问题
    .duty(duty),//占空比1-100
    .fuzhi(da_data_1),//pwm,三角波的幅值
    .data_da(pwm_tri_data),//da的数据
    .data_out_16(tri_data)
    );


//拓展第二问 循环周期序列输出
digital_shu digital_1(
    .clk(clk_125Mhz),
    .rst_n(rst_n),
    .pin(digital_pin_1),       //数字信号的频率  10M
    .data(digital_data_1),     //数字信号
    .data_num(digital_wei_1),  //数字信号的位数
    .digi_data(digi_data_1)    //io口输出
    );

digital_shu digital_2(
    .clk(clk_125Mhz),
    .rst_n(rst_n),
    .pin(digital_pin_2),       //数字信号的频率  10M
    .data(digital_data_2),     //数字信号
    .data_num(digital_wei_2),  //数字信号的位数
    .digi_data(digi_data_2)    //io口输出
    );



endmodule