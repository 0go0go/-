module fifo(
    input              clk_125Mhz,
    input              rst_n,
    input   [15:0]     ad_data,
    input   [15:0]     ad_data2,
    input   [15:0]     trigger_data,//触发电平数据
    input   [27:0]     clk_cnt,     //屏幕的传过来的采样频率
    input              trigger_mode,//触发模式上升还是下降 1为上升 0为下降
    output  [7:0]      fifo_data_8,
    output  [7:0]      fifo_data_8_2,
    output  [7:0]      fifo_data_digital,//输出的数字信号
    output  reg        data_en,      //数据是否有效
    output             clk,
    input              flag,          //是否输出数据
    output  reg        flag_full,
    output  reg        flag_full_4,   //数字信号的标志位
    input   [7:0]      data_digital,

    output             Almost_Full,
    output  [7:0]      ad_8liu  ,    // 流模式输出
    input   [7:0]      xieyi_cnt
);

//问题：当clk—cnt变小时CNT_CLK大于clk-cnt则需要重新重新搞一个周期
//reg clk;



reg clk_1;
wire [15:0] fifo_data;
wire [15:0] fifo_data_2;
reg  [27:0] cnt_clk;
always @(negedge clk_125Mhz or negedge rst_n)begin
if(~rst_n)begin
    clk_1 <= 0;
    cnt_clk <= 0;
end

else if(cnt_clk==clk_cnt-1)begin
    cnt_clk <= 0;
    clk_1<=~clk_1;
end
else begin
    cnt_clk <= cnt_clk + 1;
end
end

assign clk = (clk_cnt==0)?(~clk_125Mhz):clk_1;
wire   Empty;
wire   Full;
wire   Empty_2;
wire   Full_2;
reg    WrEn;
reg    RdEn;

//作用缓存
fifo_top_512 fifo_512(
		.Data(ad_data), //input [15:0] Data
		.WrClk(clk), //input WrClk
		.RdClk(clk), //input RdClk
		.WrEn(WrEn), //input WrEn
		.RdEn(RdEn), //input RdEn
		.Q(fifo_data), //output [15:0] Q
		.Empty(), //output Empty
		.Full() //output Full
	);

fifo_top_512 fifo_512_2(
		.Data(ad_data2), //input [15:0] Data
		.WrClk(clk), //input WrClk
		.RdClk(clk), //input RdClk
		.WrEn(WrEn), //input WrEn
		.RdEn(RdEn), //input RdEn
		.Q(fifo_data_2), //output [15:0] Q
		.Empty(), //output Empty
		.Full() //output Full
	);

///////目的在fifo中存触发电平前的1024个数据
reg  [11:0] cnt_fifo;//记录fifo的值的个数
always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    RdEn     <=  0;
    cnt_fifo <=  0;
    WrEn     <=  1;
end

else if(cnt_fifo == 12'd256)begin   //更改数据
    WrEn     <=  1;
    RdEn     <=  1;
end
else begin
    cnt_fifo <=  cnt_fifo + 1;
end
end

// wire  [15:0] data_cha;
// assign data_cha = (trigger_data>ad_data)?(trigger_data-ad_data):(ad_data-trigger_data);

// //问题：有多个满足的数使得data_en时常为1

// //到达触发电平输出信号有效
// always @(posedge clk or negedge rst_n)begin
// if(~rst_n)begin
//     data_en <= 0;
// end
// else if(data_cha<16'd200) begin//注意更改
//     data_en <= 1;
// end
// else 
//     data_en <= 0;
// end

//信号的延时
reg [15:0] ad_data_1;
reg [15:0] ad_data_2;

always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    ad_data_1 <= 0;
    ad_data_2 <= 0;
end
else begin
    ad_data_1 <= ad_data;
    ad_data_2 <= ad_data_1;
    end
end


always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    data_en <= 0;
end
else if((ad_data>=trigger_data && ad_data_1<trigger_data && trigger_mode==1)||
(ad_data<=trigger_data && ad_data_1>trigger_data && trigger_mode==0) )begin
    data_en <= 1;
end
else 
    data_en <= 0;
end

reg  WrEn_1;
reg  RdEn_1;
reg  RdEn_2;
//将16位数转化为8位
fifo_top_8 fifo_8(
		.Data(fifo_data), //input [11:0] Data
		.WrClk(clk), //input WrClk
		.RdClk(clk_125Mhz), //input RdClk
		.WrEn(WrEn_1), //input Wr//En1
		.RdEn(RdEn_1), //input RdEn//
		.Q(fifo_data_8), //output [5:0] Q
		.Empty(Empty), //output Empty
		.Full(Full) //output Full
	);

fifo_top_8 fifo_8_2(
		.Data(fifo_data_2), //input [11:0] Data
		.WrClk(clk), //input WrClk
		.RdClk(clk_125Mhz), //input RdClk
		.WrEn(WrEn_1), //input WrEn
		.RdEn(RdEn_2), //input RdEn
		.Q(fifo_data_8_2), //output [5:0] Q
		.Empty(Empty_2), //output Empty
		.Full(Full_2) //output Full
	);

reg [4:0] state;

always @(posedge clk_125Mhz or negedge rst_n)begin
if(~rst_n)begin
    RdEn_1     <=  0;
    WrEn_1     <=  0;
    state      <=  0;
    flag_full  <=  0;
end

else case(state)

    5'd0:begin
        RdEn_1     <=  0;
        WrEn_1     <=  0;
        if(data_en)begin
            state <= 1;
        end
    end

    5'd1:begin
        RdEn_1     <=  0;
        WrEn_1     <=  1;
        if(Full) begin
            RdEn_1     <=  0;
            WrEn_1     <=  0;
            state      <=  2;
            flag_full  <=  1;
        end
    end

    5'd2:begin
        if(flag)begin
            flag_full  <=  1;
            RdEn_1     <=  1;
            WrEn_1     <=  0;
            state      <=  3;
        end
    end

    5'd3:begin
        if(Empty)begin
            RdEn_1     <=  0;
            WrEn_1     <=  0;
            state      <=  4;
        end
    end

    5'd4:begin
        if(flag)begin
            flag_full  <=  0;
            RdEn_2     <=  1;
            WrEn_1     <=  0;
            state      <=  5;
        end
    end

    5'd5:begin
        if(Empty_2)begin
            RdEn_2     <=  0;
            WrEn_1     <=  0;
            state      <=  0;
        end
    end
    
endcase

end


//////////////////////////////////数字信号////////////////////////////////

//固定的分频系数

//分频

reg  [7:0] dig_cnt;
reg  dig_clk;
always @(negedge clk_125Mhz or negedge rst_n)begin
if(~rst_n)begin
    dig_clk <= 0;
    dig_cnt <= 0;
end

else if(dig_cnt == xieyi_cnt)begin
    dig_cnt <= 0;
    dig_clk<=~dig_clk;
end
else begin
    dig_cnt <= dig_cnt + 1;
end
end

reg WrEn_3;
reg RdEn_3;
wire [7:0] fif0_dig_data;//数字信号缓存
//缓存 缓存256个点
fifo_top_dig_1024 fifo_top_dig_1024(
		.Data(data_digital), //input [7:0] Data
		.WrClk(dig_clk), //input WrClk
		.RdClk(dig_clk), //input RdClk
		.WrEn(WrEn_3), //input WrEn
		.RdEn(RdEn_3), //input RdEn
		.Q(fif0_dig_data), //output [7:0] Q
		.Empty(), //output Empty
		.Full () //output Full
	);

reg  [11:0] cnt_fifo_dig;//记录fifo的值的个数
always @(posedge dig_clk or negedge rst_n)begin
if(~rst_n)begin
    RdEn_3     <=  0;
    cnt_fifo_dig <=  0;
    WrEn_3     <=  1;
end

else if(cnt_fifo_dig == 12'd256)begin   //更改数据
    WrEn_3     <=  1;
    RdEn_3     <=  1;
end
else begin
    cnt_fifo_dig <=  cnt_fifo_dig + 1;
end
end

//上升沿捕捉

//延时
reg dig_clk_1;
reg dig_clk_2;
wire  data_clk_up;//上升沿
always @(negedge dig_clk or negedge rst_n)begin
    if(~rst_n)begin
    dig_clk_1 <= 0;
    dig_clk_2 <= 0;
end
else begin
    dig_clk_1 <= data_digital[0];
    dig_clk_2 <= dig_clk_1;
end
end

assign data_clk_up = ~dig_clk_2 && dig_clk_1;

//触发后读数据并置标志位发送数据

reg WrEn_4;
reg RdEn_4;
wire full_4;
wire Empty_4;
fifo_top_dig_1024 fifo_top_dig_1024_2(
		.Data(fif0_dig_data), //input [7:0] Data
		.WrClk(dig_clk), //input WrClk
		.RdClk(clk_125Mhz), //input RdClk
		.WrEn(WrEn_4), //input WrEn
		.RdEn(RdEn_4), //input RdEn
		.Q(fifo_data_digital), //output [7:0] Q
		.Empty(Empty_4), //output Empty
		.Full (full_4) //output Full
	);

reg [4:0] state_2;

always @(posedge clk_125Mhz or negedge rst_n)begin
if(~rst_n)begin
    WrEn_4 <= 0;
    RdEn_4 <= 0;
    flag_full_4  <=  0;
    state_2     <= 0;
end

else case(state_2)

    5'd0:begin 
        if(data_clk_up)begin
        state_2 <= 1;  
        WrEn_4 <= 1;
        end  
    end
    5'd1:begin
           
        if(full_4) begin
        WrEn_4 <= 0; 
        state_2 <= 2;  
        flag_full_4  <=  1;
        end
    end

    5'd2:begin
        if(flag)begin
          RdEn_4 <= 1;    
          state_2  <= 3;
          flag_full_4  <=  0;
        end
    end

    5'd3:begin
        if(Empty_4)begin
            RdEn_4    <=  0;
            WrEn_4    <=  0;
            state_2     <=  0;
        end
    end

endcase

end

//流模式

reg  [10:0] dig_cnt_liu;
reg  dig_clk_liu;
always @(negedge clk_125Mhz or negedge rst_n)begin
if(~rst_n)begin
    dig_clk_liu <= 0;
    dig_cnt_liu <= 0;
end

else if(dig_cnt_liu == 11'd1249)begin
    dig_cnt_liu <= 0;
    dig_clk_liu<=~dig_clk_liu;
end
else begin
    dig_cnt_liu <= dig_cnt_liu + 1;
end
end


reg [10:0] cnt_liu;
reg [4:0]  state_3;
reg RdEn_5;

fifo_top_2048_16 your_instance_name(
		.Data(ad_data), //input [15:0] Data
		.WrClk(dig_clk_liu), //input WrClk //1Mhz
		.RdClk(clk_125Mhz), //input RdClk
		.WrEn(1), //input WrEn
		.RdEn(RdEn_5), //input RdEn
		.Almost_Full(Almost_Full), //output Almost_Full
		.Q(ad_8liu), //output [7:0] Q
		.Empty(), //output Empty
		.Full() //output Full
	);

always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    RdEn_5 <= 0;
    state_3 <= 0;
    cnt_liu <= 0;
end

else case(state_3)

    5'd0:begin 
        RdEn_5 <= 0;
        if(flag == 1) begin
            RdEn_5 <= 1;
            state_3 <= 1;
        end

        end  
    
    5'd1:begin
        cnt_liu <= cnt_liu[10] ? 0 : cnt_liu + 1;
		state_3 <= cnt_liu[10] ? 0 : state_3;		
    end

endcase

end


endmodule


