// Cop adamlar: fizik motoru + tus/switch/LED + OLED baglantisi
//
// AXI-Lite: 0x00000 nokta[i] {x,y,px,py} (o/y)  0x01000 baglar  0x02000 yaricap  0x03000 cift yaricap^2  0x04000 kutular
//   0x21000 yazmaclar (kelime no): 0 ID  2 INPUT  3 LED  5 OLED  6 OLED guc  8 GX  9 GY  10 HX  11 HY
//   12 AYAR {roof[9], rubber[8], fs[7:4], nb[3:0]}  13 GO y: adim sayisi  o: mesgul  14 en sert carpma  15 son kosunun suresi
`default_nettype none
module cop_adam (
    (* X_INTERFACE_INFO = "xilinx.com:signal:clock:1.0 s_axi_aclk CLK" *)
    (* X_INTERFACE_PARAMETER = "ASSOCIATED_BUSIF s_axi, ASSOCIATED_RESET s_axi_aresetn" *)
    input  wire        s_axi_aclk,
    (* X_INTERFACE_INFO = "xilinx.com:signal:reset:1.0 s_axi_aresetn RST" *)
    (* X_INTERFACE_PARAMETER = "POLARITY ACTIVE_LOW" *)
    input  wire        s_axi_aresetn,
    input  wire [17:0] s_axi_awaddr,
    input  wire [2:0]  s_axi_awprot,
    input  wire        s_axi_awvalid,
    output wire        s_axi_awready,
    input  wire [31:0] s_axi_wdata,
    input  wire [3:0]  s_axi_wstrb,
    input  wire        s_axi_wvalid,
    output wire        s_axi_wready,
    output wire [1:0]  s_axi_bresp,
    output reg         s_axi_bvalid,
    input  wire        s_axi_bready,
    input  wire [17:0] s_axi_araddr,
    input  wire [2:0]  s_axi_arprot,
    input  wire        s_axi_arvalid,
    output wire        s_axi_arready,
    output reg  [31:0] s_axi_rdata,
    output wire [1:0]  s_axi_rresp,
    output reg         s_axi_rvalid,
    input  wire        s_axi_rready,

    input  wire [4:0]  btn,                // C R L D U
    input  wire [7:0]  sw,
    output reg  [7:0]  led,
    output reg         oled_sclk,          // kart ustundeki 128x32 OLED (SSD1306)
    output reg         oled_sdin,
    output reg         oled_dc,
    output wire        oled_res,
    output wire        oled_vbat,
    output wire        oled_vdd
);
    wire clk = s_axi_aclk, rst = ~s_axi_aresetn;
    wire wr = s_axi_awvalid & s_axi_wvalid & ~s_axi_bvalid;
    assign s_axi_awready = wr; assign s_axi_wready = wr;
    assign s_axi_bresp = 2'b00; assign s_axi_rresp = 2'b00;
    reg rbusy, rd1, rd2, rd3; reg [17:0] ra; reg [31:0] reg_q;
    wire rd = s_axi_arvalid & ~rbusy;
    assign s_axi_arready = rd;
    wire wr_reg = wr & (s_axi_awaddr[17:12] == 6'b100001);

    (* ASYNC_REG = "TRUE" *) reg [12:0] in_s0, in_s1;
    reg signed [31:0] gx, gy, hx, hy; reg [9:0] cfg; reg go; reg [7:0] steps; reg [31:0] cyc;
    reg cw; reg [12:0] ca; reg [31:0] cd;
    reg [7:0] o_cnt;                        // OLED SPI sayaci
    wire busy; wire [31:0] impact, rd_cpu;

    always @(posedge clk) begin
        in_s0 <= {sw, btn}; in_s1 <= in_s0;
        cw <= wr & ~s_axi_awaddr[17]; ca <= s_axi_awaddr[14:2]; cd <= s_axi_wdata;
        go <= 1'b0;
        if (wr) s_axi_bvalid <= 1'b1; else if (s_axi_bready) s_axi_bvalid <= 1'b0;
        if (wr_reg) case (s_axi_awaddr[6:2])
            5'd3:  led <= s_axi_wdata[7:0];
            5'd8:  gx <= s_axi_wdata;  5'd9:  gy <= s_axi_wdata;
            5'd10: hx <= s_axi_wdata;  5'd11: hy <= s_axi_wdata;
            5'd12: cfg <= s_axi_wdata[9:0];
            5'd13: begin go <= 1'b1; steps <= s_axi_wdata[7:0]; end
            default: ;
        endcase
        if (go) cyc <= 0; else if (busy) cyc <= cyc + 1'b1;
        if (rd) begin ra <= s_axi_araddr; rbusy <= 1'b1; end
        rd1 <= rd; rd2 <= rd1; rd3 <= rd2;
        if (rd3) begin s_axi_rvalid <= 1'b1; s_axi_rdata <= ra[17] ? reg_q : rd_cpu; end
        else if (s_axi_rvalid & s_axi_rready) begin s_axi_rvalid <= 1'b0; rbusy <= 1'b0; end
        case (ra[6:2])
            5'd0:  reg_q <= 32'h41444D53;   // "ADMS"
            5'd2:  reg_q <= {16'd0, in_s1[12:5], 3'd0, in_s1[4:0]};
            5'd3:  reg_q <= {24'd0, led};
            5'd5:  reg_q <= {31'd0, o_cnt[7]};
            5'd13: reg_q <= {31'd0, busy | go};
            5'd14: reg_q <= impact;
            5'd15: reg_q <= cyc;
            default: reg_q <= 32'd0;
        endcase
        if (rst) begin
            s_axi_bvalid <= 0; s_axi_rvalid <= 0; rbusy <= 0; rd1 <= 0; rd2 <= 0; rd3 <= 0; cw <= 0; go <= 0;
            led <= 8'h01; gx <= 0; gy <= 0; hx <= 0; hy <= 0; cfg <= 0;
        end
    end

    fizik_motoru u_fizik (.clk(clk), .rst(rst), .cw(cw), .ca(ca), .cd(cd), .ra_cpu(ra[10:2]), .rd_cpu(rd_cpu),
        .gx(gx), .gy(gy), .hx(hx), .hy(hy), .nb(cfg[3:0]), .fs(cfg[7:4]), .rubber(cfg[8]), .roof(cfg[9]),
        .go(go & ~busy), .steps(steps), .busy(busy), .impact(impact));

    // ------------------------------------------------------------ OLED SPI, saat/16, bosta SCLK=1
    reg [2:0] oled_pw;
    reg [7:0] o_sh;
    assign oled_vdd  = ~oled_pw[0];         // P-MOS anahtarlar: 0 = acik
    assign oled_vbat = ~oled_pw[1];
    assign oled_res  =  oled_pw[2];
    always @(posedge s_axi_aclk) begin
        if (!s_axi_aresetn) begin
            oled_pw <= 3'b000; o_cnt <= 8'd0; o_sh <= 8'd0;
            oled_sclk <= 1'b1; oled_sdin <= 1'b0; oled_dc <= 1'b0;
        end else if (o_cnt[7]) begin
            oled_sclk <= o_cnt[3];          // ilk 8 vurus dusuk, sonraki 8 yuksek
            oled_sdin <= o_sh[7];
            if (o_cnt[3:0] == 4'd15) o_sh <= {o_sh[6:0], 1'b0};
            o_cnt <= (o_cnt[6:0] == 7'd127) ? 8'd0 : o_cnt + 1'b1;
        end else begin
            oled_sclk <= 1'b1;
            if (wr_reg & s_axi_awaddr[6:2] == 5'd5) begin
                o_sh <= s_axi_wdata[7:0]; oled_dc <= s_axi_wdata[8]; o_cnt <= 8'h80;
            end
            if (wr_reg & s_axi_awaddr[6:2] == 5'd6) oled_pw <= s_axi_wdata[2:0];
        end
    end

endmodule
`default_nettype wire
