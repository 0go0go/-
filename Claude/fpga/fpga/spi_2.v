module spi_2(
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
 

reg [7:0] txd_data;


reg [4:0] cnt_sck;                     //2Mhz cnt为24
reg  sck;                              //sck前一个周期                           



reg  [4:0]  cnt_num   ; 
reg  [4:0]  cnt_data  ;
reg  [3:0]  state_n   ; //根据此为设个状态机
//发送模块   在上升沿进行数据得发送
always@(posedge sys_clk or negedge sys_rst_n)begin
        if(~sys_rst_n)begin
        MOIS     <= 0;
        state_n  <= 4'd0;
        cnt_data <= 5'd7;
        sck      <= 0;
        end
        else  begin//uart_tx_en && 
        case(state_n)

        4'd0:begin
        MOIS <= 0;
        if(uart_tx_en)begin
        state_n  <= 4'd1;
        cnt_data <= 5'd7;
        txd_data <= uart_data;
        end
        end  

        4'd1:begin
        state_n <= 4'd2;    
        MOIS <= txd_data[cnt_data] ;
        cnt_data <= cnt_data - 1;
        end  
       
        //延时
        4'd2:begin
        if(cnt_sck==5'd24)begin
                cnt_sck <= 0;
                state_n  <= 3'd3;
                sck <= ~sck; 
            end
            else
            cnt_sck = cnt_sck + 1;
        end 

        4'd3:begin
        if(cnt_sck==5'd24)begin
                cnt_sck <= 0;                
                sck <= ~sck; 
                MOIS <= txd_data[cnt_data];
                if(cnt_data == 0)begin
                state_n  <= 3'd4;
                end
                else begin
                cnt_data <= cnt_data - 1;
                state_n  <= 3'd2;
                end
            end
            else
                cnt_sck = cnt_sck + 1;
        end 

        4'd4:begin
        if(cnt_sck==5'd24)begin
                cnt_sck <= 0;
                state_n  <= 3'd5;
                sck <= ~sck; 
            end
            else
            cnt_sck = cnt_sck + 1;
        end 

        4'd5:begin
        if(cnt_sck==5'd24)begin
                cnt_sck <= 0;
                state_n  <= 3'd0;
                sck <= ~sck; 
            end
            else
                cnt_sck = cnt_sck + 1;
        end 



        default: ;

        endcase  
        end
        
end

wire   sck_n;
assign sck_n = ~sck;

assign sck_shu = ((mode ==3'd0))?sck:sck_n;

endmodule



