module digital(
    input            clk,
    input            rst_n,
    input            dig_data,   //数字信号
 //   output  [15:0]   pin,        //pinlv
//    output  [8 :0]   data        //数字信号
    output      [23:0] zhan_data,
    output      [26:0] digital_pin,  //数字信号的频率
    output  reg [23:0] cnt_gao,
    output  reg [23:0] cnt_di,
    output  reg [3:0]  chuang_num,        //窗口的大小

    output      [4:0]  out_cnt_1,
    output      [4:0]  out_cnt_2,
    output      [4:0]  out_cnt_3,
    output      [4:0]  out_cnt_4,
    output      [4:0]  out_cnt_5,
    output      [4:0]  out_cnt_6,
    output      [4:0]  out_cnt_7,
    output      [4:0]  out_cnt_8
    );
         
//提取上升沿和下降沿
wire  data_up; //上升
wire  data_dec;//下降

reg   dig_data_1;//延时后的信号
reg   dig_data_2;//延时后的信号

//使用下降沿避免提取不出来信号

wire clk_data;

assign clk_data = dig_data;


always@(negedge clk or negedge rst_n)begin
if(!rst_n)begin
    dig_data_1 <= 0;
    dig_data_2 <= 0;
end
else begin
   dig_data_1  <= dig_data;
   dig_data_2  <= dig_data_1;
end
end

assign data_up  = dig_data_1 && ~dig_data_2;    //上升沿
assign data_dec = ~dig_data_1 && dig_data_2;    //下降沿


//存储数据
reg [23:0] cnt_1  ;
reg [23:0] cnt_2  ;
reg [23:0] cnt_3  ;
reg [23:0] cnt_4  ;
reg [23:0] cnt_5  ;
reg [23:0] cnt_6  ;
reg [23:0] cnt_7  ;
reg [23:0] cnt_8  ;
reg [23:0] cnt_9  ;
reg [23:0] cnt_10 ;
reg [23:0] cnt_data; //频率的计数

reg [23:0] data_chan;

//在一上升沿或在下降延时进行数据的更新

//问题：在更新时可能并没有将后续的数据处理好
//解决：重新设置个变量做数据的处理


//数组中存取的个数

always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    cnt_data <= 24'd0;
end

else if( (data_up==1 || data_dec==1) && (cnt_data > 24'd10))begin//移位
    data_chan    <= cnt_data;
    cnt_data     <= 24'd0;     
end
else begin
    cnt_data <= cnt_data +1; 
end

end

always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    cnt_1  <= 0;
    cnt_2  <= 0;
    cnt_3  <= 0;
    cnt_4  <= 0;
    cnt_5  <= 0;
    cnt_6  <= 0;
    cnt_7  <= 0;
    cnt_8  <= 0;
    cnt_9  <= 0;
    cnt_10 <= 0;
end

else if( (data_up==1 || data_dec==1))begin//移位 && (cnt_data > 24'd10)
    cnt_1    <=   data_chan + 1;
    cnt_2    <=   cnt_1;
    cnt_3    <=   cnt_2;
    cnt_4    <=   cnt_3;
    cnt_5    <=   cnt_4;
    cnt_6    <=   cnt_5;
    cnt_7    <=   cnt_6;
    cnt_8    <=   cnt_7;
    cnt_9    <=   cnt_8;
    cnt_10   <=   cnt_9;     
end

end

//除法求余数的方法
//两个都为24位

//窗口
//reg  [3:0]  chuang_num   ;     //窗口的大小
reg  [27:0] chuang_data_1;     //窗口相加的值
reg  [27:0] chuang_data_2;
reg  [3:0]  state        ;     //根据此为设个状态机
reg  [27:0] chuang_cha   ;

reg  [27:0] cnt_cha [0:3];
always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    chuang_num  <= 2;
    chuang_data_1 <= 0;
    chuang_data_2 <= 0;
    state       <= 0;
end
else begin
    case(state)
    3'd0:begin
        chuang_num  <= 2;
        chuang_data_1 <= cnt_1+cnt_2;
        chuang_data_2 <= cnt_2+cnt_3;
        chuang_cha <= chuang_data_1 - chuang_data_2;
         if((chuang_cha > 28'd10)&&(chuang_cha < 28'd268435445))begin
        state         <= 3'd1;
        end
    end 
    
    3'd1:begin
        chuang_num  <= 4;
        chuang_data_1 <= cnt_1+cnt_2+cnt_3+cnt_4;
        chuang_data_2 <= cnt_2+cnt_3+cnt_4+cnt_5;
        chuang_cha    <= chuang_data_1 - chuang_data_2;
        if((chuang_cha > 28'd10)&&(chuang_cha < 28'd268435445))begin
        state         <= 3'd2;
        end 

        cnt_cha [0]   <= (cnt_1>cnt_3)?(cnt_1 - cnt_3):(cnt_3 - cnt_1);
        cnt_cha [1]   <= (cnt_2>cnt_4)?(cnt_2 - cnt_4):(cnt_2 - cnt_4);
        if((cnt_cha [0] < 28'd10)&&(cnt_cha [1] < 28'd10))begin
        state         <= 3'd0;
        end

    end 

    3'd2:begin
        chuang_num  <= 6;
        chuang_data_1 <= cnt_1+cnt_2+cnt_3+cnt_4+cnt_5+cnt_6;
        chuang_data_2 <= cnt_2+cnt_3+cnt_4+cnt_5+cnt_6+cnt_7;
        chuang_cha <= chuang_data_1 - chuang_data_2;
        if((chuang_cha > 28'd10)&&(chuang_cha < 28'd268435445))begin
        state         <= 3'd3;
        end 

        cnt_cha [0]   <= (cnt_1>cnt_4)?(cnt_1 - cnt_4):(cnt_4 - cnt_1);
        cnt_cha [1]   <= (cnt_2>cnt_5)?(cnt_2 - cnt_5):(cnt_5 - cnt_2);
        cnt_cha [2]   <= (cnt_3>cnt_6)?(cnt_3 - cnt_6):(cnt_6 - cnt_3);
        if((cnt_cha [0] < 28'd10)&&(cnt_cha [1] < 28'd10)&&(cnt_cha [2] < 28'd10))begin
        state         <= 3'd0;
        end

    end 

    3'd3:begin
        chuang_num  <= 8;
        chuang_data_1 <= cnt_1+cnt_2+cnt_3+cnt_4+cnt_5+cnt_6+cnt_7+cnt_8;
        chuang_data_2 <= cnt_2+cnt_3+cnt_4+cnt_5+cnt_6+cnt_7+cnt_8+cnt_9;
        chuang_cha <= chuang_data_1 - chuang_data_2;
        if((chuang_cha > 28'd10)&&(chuang_cha < 28'd268435445))begin
        state         <= 3'd0;
        end 

        cnt_cha [0]   <= (cnt_1>cnt_5)?(cnt_1 - cnt_5):(cnt_5 - cnt_1);
        cnt_cha [1]   <= (cnt_2>cnt_6)?(cnt_2 - cnt_6):(cnt_6 - cnt_2);
        cnt_cha [2]   <= (cnt_3>cnt_7)?(cnt_3 - cnt_7):(cnt_7 - cnt_3);
        cnt_cha [3]   <= (cnt_4>cnt_8)?(cnt_4 - cnt_8):(cnt_8 - cnt_4);

        if((cnt_cha [0] < 28'd10)&&(cnt_cha [1] < 28'd10)&&(cnt_cha [2] < 28'd10)&&(cnt_cha [3] < 28'd10))begin
        state         <= 3'd1;
        end
    end 


    endcase

end
end

//wire [26:0] digital_pin;   //数字信号的频率

//求频率
Integer_Division_Top_27_24 pin_g_dgital(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(27'd125000000), //input [26:0] dividend
		.divisor(chuang_data_1), //input [23:0] divisor
		.remainder(), //output [23:0] remainder
		.quotient(digital_pin) //output [26:0] quotient
	);

reg [23:0] com_data;
wire [23:0] com_data_1;
reg [23:0] com_data_2;
reg [23:0] com_data_3;
reg [23:0] com_data_4;

//最大公因数
common_factor_8 com(
        .clk  (clk),
        .rst_n(rst_n),
        .cnt_1(cnt_1),  
        .cnt_2(cnt_2), 
        .cnt_3(cnt_3),
        .cnt_4(cnt_4),
        .cnt_5(cnt_5),
        .cnt_6(cnt_6),
        .cnt_7(cnt_7),
        .cnt_8(cnt_8),
        .com_data(com_data_1)
);


always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    com_data_2 <= 0;
    com_data_3 <= 0;
    com_data_4 <= 0;
end
else begin
    com_data_2 <= com_data_1;
    com_data_3 <= com_data_2;
    com_data_4 <= com_data_3;
    end
end

always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    com_data   <= 0;
end
else if(com_data_4  ==  com_data_1)begin
    com_data   <=  com_data_1;
end
end

//占空比
//wire [23:0] zhan_data;
// reg  [23:0] cnt_gao;
// reg  [23:0] cnt_di;

always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    cnt_di   <= 0;
    cnt_gao  <= 0; 
end

else if(data_up==1 )begin//移位

if(chuang_num == 2)begin
    cnt_di  <= cnt_1;
    cnt_gao <= cnt_2;  
    end

if(chuang_num == 4)begin
    cnt_di  <= cnt_1+cnt_3;
    cnt_gao <= cnt_2+cnt_4;  
end

if(chuang_num == 6)begin
    cnt_di  <= cnt_1+cnt_3+cnt_5;
    cnt_gao <= cnt_2+cnt_4+cnt_6;  
end 

if(chuang_num == 8)begin
    cnt_di  <= cnt_1+cnt_3+cnt_5+cnt_7;
    cnt_gao <= cnt_2+cnt_4+cnt_6+cnt_8;  
end 

end  
end




//计算不了小数需要乘100
wire [23:0] gao_100;
assign gao_100 = (cnt_gao<<6) + (cnt_gao<<5) + (cnt_gao<<2);
wire [23:0] cnt_he;
assign cnt_he  =  cnt_gao+cnt_di;
Integer_Division_Top_24_24 zhan(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(gao_100), //input [23:0] dividend
		.divisor(cnt_he), //input [23:0] divisor
		.remainder(), //output [23:0] remainder余数
		.quotient(zhan_data) //output [23:0] quotient 
	);

// //输出序列

reg  [23:0] data_xu   [0:7];
wire [23:0] data_shu  [0:7];
always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    data_xu[0] <= 0;    
    data_xu[1] <= 0;
    data_xu[2] <= 0;
    data_xu[3] <= 0;
    data_xu[4] <= 0;
    data_xu[5] <= 0;
    data_xu[6] <= 0;
    data_xu[7] <= 0;
end



else if(data_up==1 )begin//移位
    data_xu[0] <= cnt_1;  
    data_xu[1] <= cnt_2;
    data_xu[2] <= cnt_3;
    data_xu[3] <= cnt_4;
    data_xu[4] <= cnt_5;
    data_xu[5] <= cnt_6;
    data_xu[6] <= cnt_7;
    data_xu[7] <= cnt_8;
end  
end

genvar i;
generate
    for (i = 0; i<7 ; i = i+1 )
    begin: divLoop
         
        Integer_Division_Top_24_24 div_24_24(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(data_xu[i]), //input [23:0] dividend
		.divisor(com_data-24'd5), //input [23:0] divisor
		.remainder(), //output [23:0] remainder
		.quotient(data_shu[i]) //output [23:0] quotient
	    );
    end
endgenerate

//data会随着cnt的变换跟着变换 故需要重新将变量赋另个值

reg [23:0] data_out [0:7];
//对chuang_num进行延时处理
reg  [3:0] chuang_num_1;
always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    chuang_num_1 <= 0;
end
else 
    chuang_num_1 <= chuang_num;
end
 
reg  [4:0] cnt_num [0:7];//用来计数
genvar j;
generate
    for (j = 0; j<7 ; j = j+1 )
    begin: dataLoop

    always @(posedge clk or negedge rst_n)begin
    if(~rst_n)begin
        data_out [j]   <= 0;
        cnt_num  [j]   <= 0;
    end

    else  if(chuang_num_1 != chuang_num)begin
        data_out [j]   <=  data_shu[j];
        cnt_num  [j]    <= 0;
    end

    else if(cnt_num [j] == chuang_num )begin
        cnt_num  [j]   <= 0; 
        data_out [j]   <=  data_shu[j];
    end

    else if(data_up==1 || data_dec==1)begin
        cnt_num  [j]   <=  cnt_num  [j] + 1;
    end
    end

    end
endgenerate


assign out_cnt_1 =data_out[0];
assign out_cnt_2 =data_out[1];
assign out_cnt_3 =data_out[2];
assign out_cnt_4 =data_out[3];
assign out_cnt_5 =data_out[4];
assign out_cnt_6 =data_out[5];
assign out_cnt_7 =data_out[6];
assign out_cnt_8 =data_out[7];






// always @(posedge clk or negedge rst_n)begin
// if(~rst_n)begin

// end
// else if(chuang_num_1 != chuang_num)begin

// end
// else begin

// end

// end


endmodule

