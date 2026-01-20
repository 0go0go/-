`timescale 1ns / 1ps
module pwm(
    input         clk,
    input         rst_n,
    input [17:0]  pin,//频率 设置100为步进
    input [6:0 ]  duty,//占空比1-100
   // input [2:0 ]  boxing,//1为pwm，2为三角波
    input [15:0]  fuzhi,//pwm,三角波的幅值
    output reg [15:0]  data_da,//da的数据
    output   [15:0] data_out_16
    );


wire [20 : 0] data_1;            //相乘后的数
wire [20 : 0] data_2;            //相乘后的数
//wire [47 : 0] m_axis_dout_tdata;
//wire [47 : 0] m_axis_dout_tdata_2;
wire [20 : 0] data_gao;          //高电平持续时间
wire [20 : 0] data_di;           //低电平持续时间

    Gowin_MULT_14_7 mult1_gao(
        .dout(data_1), //output [20:0] dout
        .a(14'd12500), //input [13:0] a
        .b(duty), //input [6:0] b
        .clk(clk), //input clk
        .ce(1'd1), //input ce
        .reset(~rst_n) //input reset
    );


Integer_Division_Top div_gao(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(data_1), //input [20:0] dividend
		.divisor(pin), //input [17:0] divisor
		.remainder(), //output [17:0] remainder
		.quotient(data_gao) //output [20:0] quotient
	);

Gowin_MULT_14_7 mult1_di(
        .dout(data_2), //output [20:0] dout
        .a(14'd12500), //input [13:0] a
        .b(7'd100-duty), //input [6:0] b
        .clk(clk), //input clk
        .ce(1'd1), //input ce
        .reset(~rst_n) //input reset
    );



Integer_Division_Top div_di(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(data_2), //input [20:0] dividend
		.divisor(pin), //input [17:0] divisor
		.remainder(), //output [17:0] remainder
		.quotient(data_di) //output [20:0] quotient
	);




//写个状态机
reg  [20:0] cnt;//计数控制高低电平 
reg  [2:0]  state_n    ; //根据此为设个状态机

always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
  data_da <= fuzhi;//16'd65535
  state_n <= 3'd0;
  cnt     <= 0;
end
else
case(state_n)
        3'd0:begin
            if(cnt==data_gao-1)
            begin
            cnt <= 0;
            state_n <= 3'd1; 
            data_da <= fuzhi;//这个数为幅值
            end
            else
            cnt <= cnt + 1;
        end
        3'd1:begin
            if(cnt==data_di-1)
            begin
            cnt <= 0;
            state_n <= 3'd0;
            data_da <= 16'd0;
            end
            else
            cnt <= cnt + 1;
        end
endcase
end


wire [23:0] cnt_gao;
wire [23:0] cnt_di;
Integer_Division_Top_24_21 div_gao_1(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(24'hffffff), //input [23:0] dividend
		.divisor(data_gao), //input [20:0] divisor
		.remainder(), //output [20:0] remainder
		.quotient(cnt_gao) //output [23:0] quotient
	);

Integer_Division_Top_24_21 div_di_1(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(24'hffffff), //input [23:0] dividend
		.divisor(data_di), //input [20:0] divisor
		.remainder(), //output [20:0] remainder
		.quotient(cnt_di) //output [23:0] quotient
	);


reg [23:0] tir_data;
reg [20:0] cnt_data;
reg [2:0]  state;//状态机
always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
  cnt_data <= 0;
  state    <= 0;
  tir_data <= 0;
end
else
case(state)
        3'd0:begin
            tir_data <= tir_data + cnt_gao;
            if(cnt_data==data_gao-1)
            begin
            state <= 3'd1; 
            cnt_data <= 0;
            tir_data <= 24'hffffff;
           // data_tri <= data_shang_16;
            end
            else begin
            cnt_data <= cnt_data + 1;
           // data_tri <= data_shang_16;
            end
        end
        3'd1:begin
            tir_data <= tir_data - cnt_di;
            if(cnt_data==data_di-1)
            begin
            state <= 3'd0;
            cnt_data <= 0;
            tir_data <= 0;
           // data_tri <= data_di_16;
            end
            else begin
            cnt_data <= cnt_data + 1;
            //data_tri <= data_di_16;
            end
        end
endcase
end

wire  [39:0] data_out40;

Gowin_MULT_24_16 mul_24_16(
        .dout(data_out40), //output [39:0] dout
        .a(tir_data), //input [23:0] a
        .b(fuzhi), //input [15:0] b
        .clk(clk), //input clk
        .ce(1), //input ce
        .reset(~rst_n) //input reset
    );

assign data_out_16 = data_out40 [39:24];

// wire [36:0] data_shang;
// wire [36:0] data_shang_1;
// wire [15:0] data_shang_16;
// wire [36:0] data_di_1;
// wire [15:0] data_di_16;



// reg [20:0] cnt_data;

// Gowin_MULT_21_16 Data_shang(
//         .dout(data_shang), //output [36:0] dout
//         .a(cnt_data), //input [20:0] a
//         .b(fuzhi), //input [15:0] b
//         .clk(clk), //input clk
//         .ce(1'd1), //input ce
//         .reset(~rst_n) //input reset
//     );


// Integer_Division_Top_37_21 Data_shangchu(
// 		.clk(clk), //input clk
// 		.rstn(rst_n), //input rstn
// 		.dividend(data_shang), //input [36:0] dividend
// 		.divisor(data_gao), //input [20:0] divisor
// 		.remainder(), //output [20:0] remainder
// 		.quotient(data_shang_1) //output [36:0] quotient
// 	);

// assign  data_shang_16 = data_shang_1 [15:0];


// Integer_Division_Top_37_21 Data_xiachu(
// 		.clk(clk), //input clk
// 		.rstn(rst_n), //input rstn
// 		.dividend(data_shang), //input [36:0] dividend
// 		.divisor(21'd1000), //input [20:0] divisor//data_di
// 		.remainder(), //output [20:0] remainder
// 		.quotient(data_di_1) //output [36:0] quotient
// 	);
    
// assign  data_di_16 = data_di_1 [15:0];



// reg [15:0] data_tri;  //三角波

// wire [21:0] data_21;
// assign data_21 = data_shang[21:0];
// //////////////////////////////////

// //因为乘法和除法得原因导致数据之间存在延时，故不能在该状态机中给data_tri赋值
// //解决方法：重写个状态机

// ////////////////////////////////
// reg [2:0]  state;//状态机
// always @(posedge clk or negedge rst_n)begin
// if(!rst_n)begin
//   cnt_data <= 0;
//   state    <= 0;
// end
// else
// case(state)
//         3'd0:begin
//             if(cnt_data==data_gao-1)
//             begin
//             cnt_data <= data_di;
//             state <= 3'd1; 
//            // data_tri <= data_shang_16;
//             end
//             else begin
//             cnt_data <= cnt_data + 1;
//            // data_tri <= data_shang_16;
//             end
//         end
//         3'd1:begin
//             if(cnt_data==0)
//             begin
//             state <= 3'd0;
//            // data_tri <= data_di_16;
//             end
//             else begin
//             cnt_data <= cnt_data - 1;
//             //data_tri <= data_di_16;
//             end
//         end
// endcase
// end



// reg [2:0]  state_3;//状态机
// always @(negedge clk or negedge rst_n)begin
// if(~rst_n)begin
// data_tri <= 0;
// state_3  <= 0;
// end
// else 
// case(state_3)
//       3'd0:begin
//             if(data_di_16==fuzhi)begin
//               state_3 <= 3'd1;
//               data_tri <= data_di_16;
//             end
//         end
//       3'd1:begin
//          if(data_di_16 == 0)begin
//           state_3 <= 3'd2;
//           data_tri <= data_shang_16;
//          end
//          else begin
//          data_tri <= data_di_16;
//          end
//         end
//       3'd2:begin
//          if(data_di_16 == fuzhi)begin
//           state_3 <= 3'd1;
//           data_tri <= data_di_16;
//          end
//          else begin
//          data_tri <= data_shang_16;
//          end
//         end



// endcase
// end



endmodule
