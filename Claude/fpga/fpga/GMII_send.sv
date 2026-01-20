
module GMII_send#(
	parameter BOARD_MAC 	= 48'h03_08_35_01_AE_C2 		,//开发板MAC地址
	parameter BOARD_IP 		= {8'd192,8'd168,8'd0,8'd2}	,//开发板IP地址
	parameter BOARD_PORT	= 16'd5000,					 //开发板IP地址-端口 
	parameter DES_MAC 		= 48'hff_ff_ff_ff_ff_ff		,//目的MAC地址90:2E:16:D8:12:6E
	parameter DES_IP 		= {8'd192,8'd168,8'd0,8'd3} 	,//目的IP地址 10.16.19.227
	parameter DES_PORT		= 16'd6102, 					 //目的IP地址-端口 
	parameter DATA_SIZE		= 16'd512	



					 //数据包长度 32~1500 B
	)(
	input  				rst_n, 	
    input       [7:0]   ad_data,
	input       [7:0]   ad_data_2,
	input       [7:0]   digital_data,
	input 				GMII_GTXCLK,
	output reg  [7:0] 	GMII_TXD, 		
	output reg 			GMII_TXEN, 		
	output reg			GMII_TXER,
	output reg          flag,
	input      [7:0]    type_m,
	input               flag_full,
	input               flag_full_4,
	input      [15:0]   trigger_data,//触发电平
	input      [31:0]   pin_data,     //采样频率
	output     reg             cnt,//传模拟信号的计数 
   
    input      [31:0] digital_pin,  //数字信号的频率
    input      [31:0] cnt_gao,
    input      [31:0] cnt_di,
    input      [7:0]  chuang_num,        //窗口的大小

    input      [7:0]  out_cnt_1,
    input      [7:0]  out_cnt_2,
    input      [7:0]  out_cnt_3,
    input      [7:0]  out_cnt_4,
    input      [7:0]  out_cnt_5,
    input      [7:0]  out_cnt_6,
    input      [7:0]  out_cnt_7,
    input      [7:0]  out_cnt_8,
    
	input      [7:0]  ad_8liu,
	input             Almost_Full        
	);
//////////////////// 			      数据包发送 	        /////////////////////////////
parameter IP_HEAD_CODE = 64'h55_55_55_55_55_55_55_d5;  //7个前导码55,一个帧开始符d5
parameter DES_MAC_CODE = DES_MAC; //目的MAC地址 ff-ff-ff-ff-ff-ff, 全ff为广播包
parameter BOARD_MAC_CODE = BOARD_MAC; //开发板MAC地址
parameter DATA_TYPE = 16'H0800; // 数据包类型
parameter MAC_DATA = {DES_MAC,BOARD_MAC,16'h0800}; //目的MAC+源MAC+数据类型

reg [31:0] packet_header [6:0];     //IP数据头包
reg [31:0] check_buffer; // 检验和临时变量
reg [295:0] data_head;
reg [15:0]   cnt_4;
//enum {IDLE, CHECK_SUM, PACKET_HEAD, SEND_MAC, SEND_HEADER, DATA_HEAD,SEND_DATA, SEND_CRC,DELAY} SEND_STATE;


reg  [ 3:0]     state;
reg  [10:0]     send_cnt;
reg  [27:0]     cnt_de;
wire [31:0] 	crc_data;
reg 		 	crc_en;



always@(posedge GMII_GTXCLK)begin
	if(!rst_n)begin
		send_cnt 	<= 'd0;
		state 		<= 4'd0;
		flag        <= 0;
        cnt_de      <= 0;
		cnt         <= 0;
        cnt_4       <= 16'd0;
	end
	else
		case(state)
			4'd0:begin
				send_cnt 		<= 'd0;

				GMII_TXEN 		<= 'b0;
				GMII_TXER 		<= 'd0;
				GMII_TXD  		<= 'd0;

				if((flag_full==1&&type_m==0)||(flag_full_4==1&&type_m==1)||(type_m==3&&Almost_Full==1))begin//||type_m==6
					//IP header
					packet_header[0] <= {16'h4500,DATA_SIZE+16'd28};  //版本号：4； 包头长度：20；IP包总长(数据+20B头)
					packet_header[1] <= {{5'b00000,11'd0},16'h4000};    //包序列号+Fragment offset
					packet_header[2] <= {8'h80,8'h11,16'h0000};         //生存时间 + UDP协议 + IP包头空白检验和
					packet_header[3] <= BOARD_IP;                   	//开发板源地址
					packet_header[4] <= DES_IP;                   		//目的地址广播地址
					packet_header[5] <= {BOARD_PORT,DES_PORT};          //2个字节的源端口号和2个字节的目的端口号
					packet_header[6] <= {DATA_SIZE+16'd8,16'h0000};         	//数据长度+UDP头检验（可不用）
					data_head [31:0]     <=  32'hef_be_ad_de;

					if(type_m==1)begin
						data_head [63:32]    <=  32'h00_00_00_03; 
				    end
					 else if (type_m==3) begin
                        data_head [47:32]    <=  16'h700_04;
                        data_head [63:48]    <=  cnt_4;
                    end
					else if (cnt==0)
						data_head [63:32]    <=  32'h00_00_00_01;
					else
						data_head [63:32]    <=  32'h00_00_00_02;

					data_head [95:64]    <=  32'h00_00_02_00; //01_00_00_00_00_02_00_00_00_00_3C_47
		            
                    data_head [127:96]    <=  pin_data;
                    data_head [159:128]   <=  digital_pin;
                    data_head [191:160]   <=  cnt_gao;
                    data_head [223:192]   <=  cnt_di;
                    data_head [231:224]   <=  chuang_num;

                    data_head [239:232]   <=  out_cnt_1;
                    data_head [247:240]   <=  out_cnt_2;
                    data_head [255:248]   <=  out_cnt_3;
                    data_head [263:256]   <=  out_cnt_4;
                    data_head [271:264]   <=  out_cnt_5;
                    data_head [279:272]   <=  out_cnt_6;
                    data_head [287:280]   <=  out_cnt_7;
                    data_head [295:288]   <=  out_cnt_8;



				 	state <= 4'd1;         
				 end
			end
			
			4'd1:begin  //----------生成包头的校验和
				send_cnt <= (send_cnt == 2) ? 0 : send_cnt + 1; // 纯计数，未发送
				
				case(send_cnt)
					'd0: check_buffer <= ((packet_header[0][15:0]+packet_header[0][31:16])+(packet_header[1][15:0]
						+packet_header[1][31:16]))+(((packet_header[2][15:0]+packet_header[2][31:16])+((packet_header[3][15:0]
						+packet_header[3][31:16])))+(packet_header[4][15:0]+packet_header[4][31:16]));
					'd1: check_buffer[15:0] <= check_buffer[31:16]+check_buffer[15:0];
					'd2: packet_header[2][15:0] <= ~check_buffer[15:0];                 //header checksum
				endcase

				state <= (send_cnt == 2) ? 4'd2 : state;
			end

			4'd2:begin//----------发送8个IP前导码:7个55, 1个d5   
				send_cnt 	<= (send_cnt == 7) ? 0 : send_cnt + 1; 

				GMII_TXEN 	<= 'b1;
				GMII_TXD 	<= IP_HEAD_CODE[(7-send_cnt)*8 +: 8];

				state <= (send_cnt == 7) ? 4'd3 : state;
				
			end

			4'd3:begin //------------发送目标MAC address和源MAC address和IP包类型  ，开始CRC
				send_cnt 	<= (send_cnt == 13) ? 0 : send_cnt + 1; 
				crc_en 		<= 'b1;
				
				GMII_TXD 	<= MAC_DATA [(13-send_cnt)*8 +: 8] ;

				state 		<= (send_cnt == 13) ? 4'd4 : state;
			end

			4'd4:begin //---------发送7个32bit的IP 包头
				send_cnt 	<= (send_cnt == 'd27) ? 0 : send_cnt + 1; 

				GMII_TXD 	<= packet_header[send_cnt[10:2]][(3 - send_cnt[1:0]) * 8 +: 8];

				state <= (send_cnt == 'd27) ? 4'd5 : state;
			end



			4'd5:begin //---------发送7个32bit的IP 包头
				//send_cnt 	<= (send_cnt == 'd14) ? 0 : send_cnt + 1; 
                send_cnt 	<= send_cnt + 1;
				GMII_TXD 	<= data_head[send_cnt*8 +: 8];
                flag  <= (send_cnt == 'd34) ? 1 : 0;
				state <= (send_cnt == 'd36) ? 4'd6 : state;
			end
 
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////

			4'd6:begin //-----------发送数据包
				send_cnt 		<= (send_cnt == DATA_SIZE-1) ? 0 :send_cnt + 'b1;
             //   flag  <= (send_cnt == 'd17) ? 1 : 0;
            //    flag  		    <= 0;
			if(type_m==1)
			    GMII_TXD 		<= digital_data;
		    else if(type_m==3)
				GMII_TXD 		<= ad_8liu;
			else if(cnt==0)
				GMII_TXD 		<= ad_data; // 重复测试数据
			else
				GMII_TXD 		<= ad_data_2;

				state 			<= (send_cnt == DATA_SIZE-1) ? 4'd7: state;
			end
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////
 ///////////////////////////// ///////////////////////////// ///////////////////////////// ///////////////////////////// /////////////////////////////

			4'd7:begin //------------发送CRC包
				send_cnt 		<= (send_cnt == 'd3)? 0 : send_cnt + 1;
				crc_en 			<= 'b0;

				case(send_cnt)
					'd0: GMII_TXD <= {~crc_data[24], ~crc_data[25], ~crc_data[26], ~crc_data[27],
									 ~crc_data[28], ~crc_data[29], ~crc_data[30], ~crc_data[31]};
					'd1: GMII_TXD <= {~crc_data[16], ~crc_data[17], ~crc_data[18], ~crc_data[19],
								 	 ~crc_data[20], ~crc_data[21], ~crc_data[22], ~crc_data[23]};
					'd2: GMII_TXD <= {~crc_data[8], ~crc_data[9], ~crc_data[10], ~crc_data[11],
									 ~crc_data[12], ~crc_data[13], ~crc_data[14], ~crc_data[15]};
					'd3: GMII_TXD <= {~crc_data[0], ~crc_data[1], ~crc_data[2], ~crc_data[3],
									 ~crc_data[4], ~crc_data[5], ~crc_data[6], ~crc_data[7]};
					default: GMII_TXER <= 'd1;
				endcase

				state 			<= (send_cnt == 'd3)? 4'd8: state;
			end
			
			4'd8:begin//流模式不需要延时
				state 			<= (type_m == 8'd3)? 4'd0: 4'd9;
                /*if (cnt_4 == 16'hff)begin
                    cnt_4     <=  16'd3;
                end*/
                    cnt_4     <=  cnt_4 + 1;
			end


			4'd9:begin//------------等待帧间隔
				cnt_de <= cnt_de [25] ? 0 : cnt_de + 1;
				

				GMII_TXEN 		<= 'b0;
				GMII_TXER 		<= 'd0;
				GMII_TXD  		<= 'd0;
				cnt             <= cnt_de [25] ?~cnt:cnt;
				state <= cnt_de [25] ? 4'd0 : state;
			end

			default: state <= 4'd0;
		endcase
end


//////////////////// 			      CRC校验  		        /////////////////////////////

crc crc32_m0(
	.Clk		(~GMII_GTXCLK 	), 
	.Reset		(1'b0 			), 
	.Data_in	(GMII_TXD 		), 
	.Enable		(crc_en 		), 
	.Crc		(crc_data 		),
	.CrcNext	(  				)
	);


endmodule 
