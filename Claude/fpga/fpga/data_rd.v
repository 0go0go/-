module data_rd(
    input rst_n,
    input clk,
    input [7:0] fifo_rd_data,
    input data_en,
    
    output  reg [7:0]   mode_1,
    output   [7:0]   type_m,
    output   [15:0]  cnt_div,
    output   [15:0]  trigger_data,
    output  reg  [7:0]   da_mo  ,      //波形的种类
    output  reg [31:0]   pinlv,//波形的频率
    output  reg [7:0]    duty,//占空比
    
    //使用data_en读取
    output reg [15:0]   da_data_1,
    output reg [15:0]   da_data_2,
    output reg [15:0]   da_data_3,
    output reg [15:0]   da_data_4,
    output reg [15:0]   da_data_5,
    output reg [15:0]   da_data_6,
    output reg [15:0]   da_data_7,
    output reg [15:0]   da_data_8,
    output reg [15:0]   da_data_9,
    output reg [15:0]   da_data_10,
    output reg [9:0]    cnt_num,//addr
    output reg [7:0]    da_hui,         //手绘波形
    output reg          da_flag,         //开始标志位
    
    output reg [7:0]    digital_data_1, //数字信号序列
    output reg [7:0]    digital_wei_1,   //数字信号位数
    output reg [31:0]    digital_pin_1,   //pinlv
    output reg [7:0]    digital_data_2, //数字信号序列
    output reg [7:0]    digital_wei_2,   //数字信号位数
    output reg [31:0]    digital_pin_2,   //pinlv
    output reg [7:0]     xieyi_cnt
);

// reg [15:0] da_data [0:9];
// assign   da_data_1  =da_data[0] ;
// assign   da_data_2  =da_data[1] ;
// assign   da_data_3  =da_data[2] ;
// assign   da_data_4  =da_data[3] ;
// assign   da_data_5  =da_data[4] ;
// assign   da_data_6  =da_data[5] ;
// assign   da_data_7  =da_data[6] ;
// assign   da_data_8  =da_data[7] ;
// assign   da_data_9  =da_data[8] ;
// assign   da_data_10 =da_data[9] ;

reg [7:0] data_1;
reg [7:0] data_2;
reg [7:0] data_3;
reg [7:0] data_4;
reg [7:0] data_5;
reg [7:0] data_6;
reg [7:0] data_7;

assign type_m = data_2;
assign trigger_data = {data_5,data_6};//data_7
assign cnt_div ={data_3,data_4};

//reg data_fifo;
reg [4:0] state;
reg [5:0] cnt;

always @(posedge clk or negedge rst_n)begin
if(~rst_n)begin
    
    state <= 0;
    cnt    <= 0;
    data_1 <= 0;
    data_2 <= 0;
    cnt_num <= 0;
end
else begin
case(state)
    5'd0:
    begin
        if(fifo_rd_data == 8'hde) begin      //如果FIFO不为空，可以开始发送
          
        end   
      state <= 5'd1;
    end
    
    5'd1:
    begin
        if(data_en)begin
            data_1 <= fifo_rd_data;
            if(fifo_rd_data==8'had||fifo_rd_data==8'hed)begin
            state <= 5'd26;
            end
            else
            state <= 5'd0;
        end
    end
        
    5'd26:
    begin
        if(data_en)begin
            mode_1 <= fifo_rd_data;
            state <= 5'd27;
        end
    end

    5'd27:
    begin
        if(data_en)begin
            xieyi_cnt <= fifo_rd_data;
            state <= 5'd2;
        end
    end

    5'd2:
    begin
        if(data_en)begin
            data_2 <= fifo_rd_data;
            state <= 5'd3;
        end
    end
    
    5'd3:
    begin
        if(data_en)begin
            data_3 <= fifo_rd_data;
            state <= 5'd4;
        end
    end

    5'd4:
    begin
        if(data_en)begin
            data_4 <= fifo_rd_data;
            state <= 5'd5;
        end
    end

    5'd5:
    begin
        if(data_en)begin
            data_5 <= fifo_rd_data;
            state <= 5'd6;
        end
    end

     5'd6:
    begin
        if(data_en)begin
            data_6 <= fifo_rd_data;
            state <= 5'd20;
        end
    end

     5'd20:
    begin
        if(data_en)begin
            digital_data_1 <= fifo_rd_data;
            state <= 5'd21;
        end
    end

     5'd21:
    begin
        if(data_en)begin
            digital_wei_1 <= fifo_rd_data;
            state <= 5'd22;
        end
    end
     5'd22:
    begin
        if(data_en)begin
            if(cnt==0) digital_pin_1[31:24] <= fifo_rd_data;
            else if (cnt==1) digital_pin_1[23:16] <= fifo_rd_data;
            else if (cnt==2) digital_pin_1[15:8] <= fifo_rd_data;
            else if (cnt==3) digital_pin_1[7:0] <= fifo_rd_data;

            if(cnt==6'd3)begin
                cnt <= 0;
                state <= 5'd23;
            end
            else
                cnt <= cnt + 1;
        end
    end

    5'd23:
    begin
        if(data_en)begin
            digital_data_2 <= fifo_rd_data;
            state <= 5'd24;
        end
    end

     5'd24:
    begin
        if(data_en)begin
            digital_wei_2 <= fifo_rd_data;
            state <= 5'd25;
        end
    end
     5'd25:
    begin
        if(data_en)begin
            if(cnt==0) digital_pin_2[31:24] <= fifo_rd_data;
            else if (cnt==1) digital_pin_2[23:16] <= fifo_rd_data;
            else if (cnt==2) digital_pin_2[15:8] <= fifo_rd_data;
            else if (cnt==3) digital_pin_2[7:0] <= fifo_rd_data;

            if(cnt==6'd3)begin
                cnt <= 0;
                state <= 5'd7;
            end
            else
                cnt <= cnt + 1;
        end
    end



//ba波形
     5'd7:
    begin
        if(data_en)begin
            da_mo <= fifo_rd_data;
            state <= 5'd8;
        end
    end
//频率
    5'd8:
    begin
        if(data_en)begin
            if(cnt==0) pinlv[31:24] <= fifo_rd_data;
            else if (cnt==1) pinlv[23:16] <= fifo_rd_data;
            else if (cnt==2) pinlv[15:8] <= fifo_rd_data;
            else if (cnt==3) pinlv[7:0] <= fifo_rd_data;

            if(cnt==6'd3)begin
                cnt <= 0;
                state <= 5'd9;
            end
            else
                cnt <= cnt + 1;
        end
    end
//占
    5'd9:
    begin
        if(data_en)begin
            duty <= fifo_rd_data;
            state <= 5'd10;
        end
    end
//幅值
    // 5'd10:
    // begin
    //     if(data_en)begin
    //         if(cnt==0) da_data[cnt_num][15:8] <= fifo_rd_data;
    //         else       da_data[cnt_num][7:0] <= fifo_rd_data;

    //         if(cnt==10'd1)begin
    //             cnt <=0;
    //             cnt_num <= cnt_num + 1;
    //         end
    //         else
    //             cnt <= cnt + 1;

    //         if(cnt_num == 10'd9)begin
    //             state <= 5'd0;
    //             cnt_num <= 0;
    //             da_flag <= 1;
    //         end
    //     end
    // end
    5'd10:
    begin
        if(data_en)begin
            if(cnt==0)           da_data_1[15:8] <= fifo_rd_data;
            else if (cnt==6'd1)  da_data_1[7:0] <= fifo_rd_data;
            else if (cnt==6'd2)  da_data_2[15:8]<= fifo_rd_data;
            else if (cnt==6'd3)  da_data_2[7:0]  <= fifo_rd_data;
            else if (cnt==6'd4)  da_data_3[15:8]<= fifo_rd_data;
            else if (cnt==6'd5)  da_data_3[7:0]  <= fifo_rd_data;
            else if (cnt==6'd6)  da_data_4[15:8]<= fifo_rd_data;
            else if (cnt==6'd7)  da_data_4[7:0]  <= fifo_rd_data;
            else if (cnt==6'd8)  da_data_5[15:8]<= fifo_rd_data;
            else if (cnt==6'd9)  da_data_5[7:0]  <= fifo_rd_data;
            else if (cnt==6'd10) da_data_6[15:8]<= fifo_rd_data;
            else if (cnt==6'd11) da_data_6[7:0]  <= fifo_rd_data;
            else if (cnt==6'd12) da_data_7[15:8]<= fifo_rd_data;
            else if (cnt==6'd13) da_data_7[7:0]  <= fifo_rd_data;
            else if (cnt==6'd14) da_data_8[15:8]<= fifo_rd_data;
            else if (cnt==6'd15) da_data_8[7:0]  <= fifo_rd_data;
            else if (cnt==6'd16) da_data_9[15:8]<= fifo_rd_data;
            else if (cnt==6'd17) da_data_9[7:0]  <= fifo_rd_data;
            else if (cnt==6'd18) da_data_10[15:8]<= fifo_rd_data;
            else if (cnt==6'd19) da_data_10[7:0]  <= fifo_rd_data;
            
            if(cnt==6'd21)begin
                cnt <= 0;
                state <= 5'd11;
            end
            else
                cnt <= cnt + 1;
            end
    end
    




    5'd11:
    begin
       
        if(data_en)begin
            da_hui <= fifo_rd_data;
           
            if(cnt_num == 10'd511)begin
                state <= 5'd0;
                cnt_num <= 0;
            end
           else begin
                cnt_num <= cnt_num + 1;
                da_flag <= 1;
           end
        end
        else
        da_flag <= 0;
    end


    default:;
        endcase

end



end


    endmodule