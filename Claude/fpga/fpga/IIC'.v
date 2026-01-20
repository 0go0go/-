module IIC(
	input 			sys_clk,	//50M系统时钟
	input 			sys_rst_n,	//系统复位
	input	[7:0] 	uart_data,	//发送的8位置数据
	input			   uart_tx_en,	//发送使能信号
	output reg 		SCL,     	//空闲默认高电平
    output reg      SDA        //空闲默认高电平
);
 
reg [7:0] txd_data;
/*
问题：在sck的什么时候反转电平
*/

reg [7:0]    uart_data_1;
reg          flag;                       //开始传输停止传输
reg [4:0]    cnt ;                       //2Mhz cnt为24 
reg [7:0]    data_cnt;                   //传输第几位数据
//直接用状态来实现
reg [3:0] state;//状态机
always @(posedge sys_clk or negedge sys_rst_n)begin
if(~sys_rst_n)begin
    SCL      <= 1   ;  //空闲默认高电平
    SDA      <= 1   ;
    state    <= 4'd0;
    data_cnt<= 7   ;  //先传第0位数据
end

//保证在SCl高电平时SDA数据稳定，在低电平时变换
else   
    case(state)
    4'd0:if(uart_tx_en)begin
         uart_data_1 <= uart_data;
         state       <= 4'd1;
         data_cnt    <= 7;
         end
//sda拉低起始位
    4'd1:begin
         SDA <= 0;//sda下降沿开始
         state <= 4'd2;
         end
//延时
    4'd2:begin
         if(cnt==24)begin
            cnt   <= 0;
            state <= 4'd3;
         end
         else
            cnt   <= cnt + 1;    
         end 
//将SCl拉低
    4'd3:begin
      SCL <= 0;
         state <= 4'd4;
         end  
//延时
    4'd4:begin
         if(cnt==12)begin
            cnt   <= 0;
            state <= 4'd5;
         end
         else
            cnt   <= cnt + 1;    
         end 
//SDA传输第一个数据
    4'd5:begin 
        SDA <= uart_data_1[data_cnt];
        
        state <= 4'd6;
         end 
//
//延时
    4'd6:begin
         if(cnt==11)begin
            cnt   <= 0;
            state <= 4'd7;
         end
         else
            cnt   <= cnt + 1;    
         end 
//将SCl拉高
    4'd7:begin
      SCL <= 1;
       if(data_cnt==0)begin
         state <= 4'd8; 
         data_cnt <= 7;
         end
         else begin
         data_cnt <= data_cnt - 1  ;//下一次传输下一位数据
         state <= 4'd2;
         end
         end  
//数据传输完成后
//等待数据确认
    4'd8:begin//延时
      if(cnt==24)begin
            cnt   <= 0;
            state <= 4'd9;
            SCL   <= 0;
         end
         else
            cnt   <= cnt + 1;
         end
    //sda拉低起始位
    4'd9:begin
         SDA <= 0;//sda下降沿开始
         state <= 4'd10;
         end
    
//停止位
       4'd10:begin
         if(cnt==24)begin
            cnt   <= 0;
            state <= 4'd11;
         end
         else
            cnt   <= cnt + 1;    
         end 
//将SSDA
    4'd11:begin
      SDA <= 0;
         state <= 4'd12;
         end  
//延时
    4'd12:begin
         if(cnt==12)begin
            cnt   <= 0;
            state <= 4'd13;
         end
         else
            cnt   <= cnt + 1;    
         end   
//将S拉低
    4'd13:begin
      SCL <= 1;
         state <= 4'd14;
         end 
    4'd14:begin
         if(cnt==12)begin
            cnt   <= 0;
            state <= 4'd15;
         end
         else
            cnt   <= cnt + 1;    
         end  
     4'd15:begin
      SDA <= 1;
         state <= 4'd0;
         end 
        default: ;

endcase
end

endmodule
