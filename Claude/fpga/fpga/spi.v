module spi(
	input 			sys_clk,	//50M系统时钟
	input 			sys_rst_n,	//系统复位
	input	[7:0] 	uart_data,	//发送的8位置数据
	input			uart_tx_en,	//发送使能信号
    input   [2:0]   mode,       //spi四种模式   
	output    		sck_shu,     	//时钟线
    output reg      MOIS        //主机输出从机输入
 //   output reg      cs          //片选
 //   output reg      NSS         //低电平有效 
);
 


/*
spi模式只需要改高低电平和反转
*/


reg [7:0] txd_data;
/*
问题：在sck的什么时候反转电平
*/

reg [4:0] cnt_sck;                     //2Mhz cnt为24
reg [4:0] cnt_sck_2;
reg  sck;                              //sck前一个周期
reg  sck_1;                           
//产生sck时钟 
always @(posedge sys_clk or negedge sys_rst_n)begin
if(~sys_rst_n)begin
    sck_1 <=  0;
end
else begin
    sck_1 <=  sck;               //相当于延时一个时钟
end
end
//

reg  [4:0]  cnt_num  ; 
 
reg  [2:0]  state    ; //根据此为设个状态机
//发送模块   在上升沿进行数据得发送
always@(posedge sys_clk or negedge sys_rst_n)begin
        if(~sys_rst_n)begin
        cnt_sck <= 0;
        sck     <= 0; 
        state   <= 0;
        cnt_num <= 0;
        txd_data <= uart_data;
        end
        else begin//uart_tx_en && 
        case(state)
        3'd0:begin
            if(uart_tx_en)begin
            state  <=1;
            sck     <= 0;
            txd_data <= uart_data;
            end
        end  

        3'd1:begin
            if(cnt_sck==24)begin
                cnt_sck <= 0;
                state  <= 3'd2;
            end
            else
            cnt_sck <= cnt_sck + 1;  
        end
       
       3'd2:begin
        if(cnt_num == 5'd15)begin
            state  <= 3'd0;
            sck <= ~sck;
            cnt_num <= 0;
        end
        else begin
            sck <= ~sck;
            cnt_num <= cnt_num + 1;
            state  <= 3'd1;
        end
        end
        endcase  
        end
end




wire sck_p;                      
assign sck_p = sck &  ~sck_1;     //下降沿捕捉


reg  [3:0]  state_n    ; //根据此为设个状态机
//发送模块   在上升沿进行数据得发送
always@(posedge sys_clk or negedge sys_rst_n)begin
        if(~sys_rst_n)begin
        MOIS     <= 0;
        state_n  <= 0;
        

        end
        else if(sck_p)begin//uart_tx_en && 
        case(state_n)
        3'd0:begin
        state_n <= 3'd1;
        MOIS  <= txd_data[7] ;
        end  

        3'd1:begin
        state_n <= 3'd2;
        MOIS  <= txd_data[6] ;
        end   

        3'd2:begin
        state_n <= 3'd3;
        MOIS  <= txd_data[5] ;
        end

        3'd3:begin
        state_n <= 3'd4;
        MOIS  <= txd_data[4] ;
        end

        3'd4:begin
        state_n <= 3'd5;
        MOIS  <= txd_data[3] ;
        end

        3'd5:begin
        state_n <= 3'd6;
        MOIS  <= txd_data[2] ;
        end

        3'd6:begin
        state_n <= 3'd7;
        MOIS <= txd_data[1] ;
        end

        3'd7:begin
        state_n <= 3'd0;
        MOIS  <= txd_data[0] ;
        end

        default: ;

        endcase  
        end
end

// reg  sck_mode;

// always @(posedge sys_clk or negedge sys_rst_n)begin
// if(~sys_rst_n)begin
//     sck_mode <= 0;
// end
// else if((mode == 3'd1)||(mode ==3'd3))begin
//     sck_mode <= 0;
// end
// else
//     sck_mode <= 1;
// end

wire   sck_n;
assign sck_n = ~sck_1;

assign sck_shu = ((mode ==3'd0))?sck_1:sck_n;

endmodule
