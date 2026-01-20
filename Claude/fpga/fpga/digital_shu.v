module digital_shu(
    input            clk,
    input            rst_n,
    input   [23:0]   pin,       //数字信号的频率  10M
    input   [7 :0]   data,      //数字信号
    input   [3 :0]   data_num,  //数字信号的位数
    output   reg     digi_data  //io口输出
    );
        
wire [27:0] cnt_pin; //125M为27位S

Integer_Division_Top_28_24 cnt_ji(
		.clk(clk), //input clk
		.rstn(rst_n), //input rstn
		.dividend(28'd125000000), //input [26:0] dividend
		.divisor(pin), //input [23:0] divisor
		.remainder(), //output [23:0] remainder
		.quotient(cnt_pin) //output [26:0] quotient
	);


reg [27:0] cnt;    //作用是来控制频率
reg [3 :0] cnt_num;//控制输出第几位


always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
cnt       <=  0;
cnt_num   <=  0;
digi_data <=  0;
end
else begin
        if(cnt==cnt_pin - 1) begin
        digi_data <= data[cnt_num];
        cnt       <= 0;
        if(cnt_num == data_num - 1)begin
        cnt_num   <= 0;
        end
        else
        cnt_num   <= cnt_num + 1;
        end
        else begin
        digi_data <= data[cnt_num];
        cnt   <= cnt + 1;
        end
    end
end

    
endmodule

