module cepin_top(
    input sys_clk,
    input rst_n,
    input in_data,
    output [27:0] div
    );
wire clk;

reg        [27:0]      pin           ;//pinlv
reg        [23:0]      cnt           ;
reg                    flag          ;
reg                    flag_1        ;
reg        [23:0]      cnt_data      ;
reg        [23:0]       cnt_data_y     ;
reg        [23:0]       cnt_data_1     ;
reg        [27:0]      cnt_pin       ;
wire       [48:0]      data_pin      ;

wire clk;//125Mhz
assign clk = sys_clk;

//软件闸门
always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    cnt <= 0;
    flag <=0;
end
else if(cnt == 24'd99999)begin
    cnt <= 0;
    flag <= ~flag;
end
else
    cnt <= cnt +1;
end

//实际闸门
reg dig_data_1;
reg dig_data_2;


always@(negedge clk or negedge rst_n)begin
if(!rst_n)begin
    dig_data_1 <= 0;
    dig_data_2 <= 0;
end
else begin
   dig_data_1  <= in_data;
   dig_data_2  <= dig_data_1;
end
end


assign data_up  = dig_data_1 && ~dig_data_2;    //上升沿


always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    flag_1 <= 0;
    cnt_data <= 0;
end
else if(flag == 1 && data_up)begin
    flag_1 <=1;
    cnt_data <= cnt_data +1;
end 
else if(flag == 0 && data_up)begin
    flag_1 <= 0;
    cnt_data <= 0;
end 
end


always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    cnt_data_y <= 0;
end
else 
    cnt_data_y <= cnt_data;
end



always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    cnt_data_1 <= 0;
end
else if(flag_1 == 0 && cnt_data_y != 0)begin
    cnt_data_1 <= cnt_data_y;
end
else
     cnt_data_1 <= cnt_data_1;
end



//测频


always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    
    cnt_pin <= 0;
end
else if(flag_1 == 1)
    cnt_pin <= cnt_pin+1;
else begin
    //pin <= cnt_pin;
    cnt_pin <= 0;
end
end



always @(posedge clk or negedge rst_n)begin
if(!rst_n)begin
    pin <= 0;
    
end
else if(flag_1 == 0 && cnt_pin != 0)begin
    pin <= cnt_pin;
  
end
else
     pin <= pin;
end


Integer_Division_Top_28_24 Integer_Division_Top_28_24(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(pin), //input [27:0] dividend
		.divisor(cnt_data_1), //input [23:0] divisor
		.remainder(), //output [23:0] remainder
		.quotient(div) //output [27:0] quotient
	);


endmodule
