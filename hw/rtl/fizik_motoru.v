// Cop adam fizik motoru: Verlet + eklem cozucu + adam-adam + kutu/duvar carpismasi, hepsi donanimda.
// sw/fizik_model.c ile bit-bit ayni. Konumlar Q11.20 piksel, bir adim = 1 ms, adimda 3 tekrar.
`default_nettype none
module fizik_motoru (
    input  wire        clk, rst,
    // yapilandirma (motor dururken yazilir)
    input  wire        cw,                  // yazma vurusu
    input  wire [12:0] ca,                  // kelime adresi
    input  wire [31:0] cd,
    input  wire [8:0]  ra_cpu,              // {nokta[6:0], alan[1:0]}
    output reg  [31:0] rd_cpu,
    input  wire signed [31:0] gx, gy, hx, hy,
    input  wire [3:0]  nb, fs,
    input  wire        rubber, roof,
    input  wire        go,
    input  wire [7:0]  steps,
    output wire        busy,
    output reg  [31:0] impact
);
    localparam NK = 4'd11;
    (* ram_style = "distributed" *) reg signed [31:0] X [0:127], Y [0:127], PX [0:127], PY [0:127];
    (* ram_style = "distributed" *) reg [8:0]  CI [0:31];   // {min, b, a}
    (* ram_style = "distributed" *) reg [31:0] CL [0:31];
    (* ram_style = "distributed" *) reg [31:0] RR [0:15];
    (* ram_style = "distributed" *) reg [31:0] PL [0:255];
    reg signed [31:0] kx0 [0:7], ky0 [0:7], kx1 [0:7], ky1 [0:7];
    reg [5:0] ke [0:7];                                     // {acik, e[4:0]}

    // kelime adresi: 0x0000 nokta, 0x0400 baglar, 0x0800 yaricap, 0x0C00 cift, 0x1000 kutu
    always @(posedge clk) if (cw) case (ca[12:10])
        3'd1: if (ca[0]) CL[ca[5:1]] <= cd; else CI[ca[5:1]] <= cd[8:0];
        3'd2: RR[ca[3:0]] <= cd;
        3'd3: PL[ca[7:0]] <= cd;
        3'd4: case (ca[2:0])
            3'd0: kx0[ca[5:3]] <= cd; 3'd1: ky0[ca[5:3]] <= cd; 3'd2: kx1[ca[5:3]] <= cd; 3'd3: ky1[ca[5:3]] <= cd;
            3'd4: ke[ca[5:3]] <= cd[5:0]; default: ; endcase
        default: ;
    endcase

    localparam IDLE=0, I0=1, I1=2, I2=3, I3=4, I4=5, I5=6, C0=7, C1=8, S0=9, S1=10, S2=11, S3=12, S4=13, S5=14, S6=15, S7=16, S8=17, S9=18, SA=19,
               P0=20, P1=21, PS=22, PR=23, PN=24, L0=25, L1=26, B0=27, B1=28, H0=29, H1=30, H2=31, L9=32, NX=33;
    reg [5:0] st;
    assign busy = (st != IDLE);

    reg [7:0] nstep; reg [1:0] it;
    reg [6:0] ia, ib, base;                 // nokta adresleri, adam tabani
    reg [3:0] ka, kb, bod;                  // nokta turu, adam no
    reg [4:0] ci;
    wire [6:0] np = {3'd0, nb} * 7'd11;

    // okuma kapilari
    wire [6:0] pa = busy ? ia : ra_cpu[8:2];
    wire signed [31:0] qx = X[pa], qy = Y[pa], qpx = PX[pa], qpy = PY[pa];
    wire signed [31:0] wx = X[ib], wy = Y[ib];
    always @(posedge clk) case (ra_cpu[1:0]) 2'd0: rd_cpu <= qx; 2'd1: rd_cpu <= qy; 2'd2: rd_cpu <= qpx; default: rd_cpu <= qpy; endcase

    // yazma kapisi
    reg wex, wep; reg [6:0] wa; reg signed [31:0] dX, dY, dPX, dPY;
    wire cp = cw & (ca[12:10] == 3'd0);
    wire [6:0] wad = wex | wep ? wa : ca[8:2];
    always @(posedge clk) begin
        if (wex | (cp & ca[1:0] == 2'd0)) X[wad]  <= wex ? dX : cd;
        if (wex | (cp & ca[1:0] == 2'd1)) Y[wad]  <= wex ? dY : cd;
        if (wep | (cp & ca[1:0] == 2'd2)) PX[wad] <= wep ? dPX : cd;
        if (wep | (cp & ca[1:0] == 2'd3)) PY[wad] <= wep ? dPY : cd;
    end

    reg signed [31:0] xa, ya, pxa, pya, xb, yb, vx, vy;
    reg signed [31:0] dx, dy;
    reg [31:0] l2; reg [1:0] tip;
    reg signed [21:0] ex, ey; reg [42:0] m1, m2; reg [43:0] d2, den, rem; reg [16:0] q; reg [4:0] n;
    reg signed [17:0] kf; reg signed [49:0] px1, py1, px2, py2;
    wire signed [17:0] q0 = $signed({1'b0, q}) - 18'sd32768;
    wire signed [19:0] q3 = q0 * 3;
    wire signed [31:0] cx = px2[47:16], cy = py2[47:16];
    wire [43:0] rem2 = (n == 5'd0) ? rem : {rem[42:0], 1'b0};
    wire ge = rem2 >= den;
    function signed [31:0] kis(input signed [31:0] v); kis = v > 32'sd524287 ? 32'sd524287 : v < -32'sd524288 ? -32'sd524288 : v; endfunction

    // cift tarama boru hatti
    reg v1, v2; reg [6:0] j1, j2; reg [3:0] kj1, kj2; reg [31:0] rs1, rs2; reg signed [31:0] xb1, yb1; reg [31:0] ax2, ay2;
    wire signed [31:0] tdx = xb1 - xa, tdy = yb1 - ya;
    wire hit = v2 & (ax2 < rs2) & (ay2 < rs2);
    wire [6:0] jbeg = base + 7'd11;

    // carpisma
    reg signed [31:0] r, wmaxx, wmaxy, wtop; reg [1:0] wi; reg [3:0] bi;
    reg signed [31:0] a_, c_, d_, e_, bL, bR, bT, bB; reg pos;
    reg hv, hneg; reg signed [31:0] ht, hvn, hvt; reg [4:0] he; reg hret;   // hv: dusey eksen, hret: kutudan geldi
    wire signed [31:0] ho = hneg ? -hvn : hvn;
    wire signed [37:0] hmul = hvn * $signed({1'b0, he});
    wire signed [31:0] hmd = hmul[35:4];

    task next_c; begin if (ci == 5'd17) begin ci <= 0; if (bod + 1'b1 == nb) begin bod <= 0; base <= 0; ia <= 0; ka <= 0; st <= 6'd35; end else begin bod <= bod + 1'b1; base <= base + 7'd11; st <= C0; end end
        else begin ci <= ci + 1'b1; st <= C0; end end endtask

    always @(posedge clk) begin
        wex <= 1'b0; wep <= 1'b0;
        case (st)
        IDLE: if (go) begin impact <= 0; nstep <= steps; ia <= 0; ka <= 0; it <= 0; st <= (steps == 0 || nb == 0) ? IDLE : I0; end
        // ---- hareket
        I0: begin xa <= qx; ya <= qy; pxa <= qpx; pya <= qpy; st <= I1; end
        I1: begin vx <= xa - pxa; vy <= ya - pya; st <= I2; end
        I2: begin vx <= vx - (vx >>> 11); vy <= vy - (vy >>> 11); st <= I3; end
        I3: begin vx <= kis(vx) + gx; vy <= kis(vy) + gy; st <= I4; end
        I4: begin if (ka == 0) begin vx <= vx + hx; vy <= vy + hy; end st <= I5; end
        I5: begin
            wex <= 1'b1; wep <= 1'b1; wa <= ia; dX <= xa + vx; dY <= ya + vy; dPX <= xa; dPY <= ya;
            ia <= ia + 1'b1; ka <= (ka == NK - 1) ? 4'd0 : ka + 1'b1;
            if (ia + 1'b1 == np) begin ci <= 0; bod <= 0; base <= 0; st <= C0; end else st <= I0;
        end
        // ---- eklemler
        C0: begin ia <= base + CI[ci][3:0]; ib <= base + CI[ci][7:4]; tip <= {1'b0, CI[ci][8]}; l2 <= CL[ci]; st <= C1; end
        C1: begin xa <= qx; ya <= qy; xb <= wx; yb <= wy; st <= S0; end
        // ---- ortak cozucu
        S0: begin dx <= xb - xa; dy <= yb - ya; st <= S1; end
        S1: begin ex <= dx >>> 10; ey <= dy >>> 10; st <= S2; end
        S2: begin m1 <= ex * ex; m2 <= ey * ey; st <= S3; end
        S3: begin d2 <= m1 + m2; st <= S4; end
        S4: begin den <= d2 + l2; rem <= l2; q <= 0; n <= 0;
            if (tip != 0 && d2 >= {12'd0, l2}) begin if (tip[1]) st <= PR; else next_c; end else st <= S5; end
        S5: begin rem <= ge ? rem2 - den : rem2; q <= {q[15:0], ge}; n <= n + 1'b1; if (n == 5'd16) st <= S6; end
        S6: begin kf <= tip == 2'd1 ? q0 >>> 2 : tip == 2'd2 ? q3 >>> 2 : rubber ? q0 >>> 4 : q0; st <= S7; end
        S7: begin px1 <= dx * kf; py1 <= dy * kf; st <= S8; end
        S8: begin px2 <= px1; py2 <= py1; st <= S9; end
        S9: begin wex <= 1'b1; wa <= ia; dX <= xa - cx; dY <= ya - cy; st <= SA; end
        SA: begin wex <= 1'b1; wa <= ib; dX <= xb + cx; dY <= yb + cy; if (tip[1]) st <= PR; else next_c; end
        // ---- adam-adam: vurus basina bir cift
        P0: begin v1 <= 0; v2 <= 0; ib <= jbeg; kb <= 0; if (bod + 1'b1 >= nb) begin ia <= 0; ka <= 0; st <= L0; end else st <= P1; end
        P1: begin
            if (ib != np) begin ib <= ib + 1'b1; kb <= (kb == NK - 1) ? 4'd0 : kb + 1'b1; end
            v1 <= (ib != np); j1 <= ib; kj1 <= kb; xb1 <= wx; yb1 <= wy; rs1 <= RR[ka] + RR[kb];
            v2 <= v1; j2 <= j1; kj2 <= kj1; rs2 <= rs1; ax2 <= tdx[31] ? -tdx : tdx; ay2 <= tdy[31] ? -tdy : tdy;
            if (hit) begin ib <= j2; kb <= kj2; l2 <= PL[{ka, kj2}]; tip <= 2'd2; v1 <= 0; v2 <= 0; st <= PS; end
            else if (ib == np && !v1) st <= PN;
        end
        PS: begin xb <= wx; yb <= wy; st <= S0; end
        PR: begin ib <= ib + 1'b1; kb <= (kb == NK - 1) ? 4'd0 : kb + 1'b1; st <= 6'd34; end   // a noktasi yazildi, bir vurus bekle
        6'd34: begin xa <= qx; ya <= qy; v1 <= 0; v2 <= 0; st <= P1; end
        PN: begin
            ia <= ia + 1'b1;
            if (ka == NK - 1) begin ka <= 0; base <= base + 7'd11; bod <= bod + 1'b1; end else ka <= ka + 1'b1;
            st <= 6'd35;
        end
        6'd35: begin xa <= qx; ya <= qy; st <= P0; end
        // ---- duvarlar ve kutular
        L0: begin xa <= qx; ya <= qy; pxa <= qpx; pya <= qpy; r <= RR[ka]; wi <= 0; bi <= 0; st <= L1; end
        L1: begin
            hret <= 1'b0; he <= 5'd7; st <= H0; wi <= wi + 1'b1;
            case (wi)
            2'd0: begin hv <= 0; hneg <= 0; ht <= r; if (!(xa < r)) st <= L1; end
            2'd1: begin hv <= 0; hneg <= 1; ht <= 32'sd133169152 - r; if (!(xa > 32'sd133169152 - r)) st <= L1; end
            2'd2: begin hv <= 1; hneg <= 0; ht <= roof ? r : r - 32'sd31457280; if (!(ya < (roof ? r : r - 32'sd31457280))) st <= L1; end
            2'd3: begin hv <= 1; hneg <= 1; ht <= 32'sd32505856 - r; hret <= 1'b1; if (!(ya > 32'sd32505856 - r)) st <= B0; end
            endcase
        end
        B0: begin
            bL <= kx0[bi[2:0]] - r; bR <= kx1[bi[2:0]] + r; bT <= ky0[bi[2:0]] - r; bB <= ky1[bi[2:0]] + r;
            if (bi[3]) st <= L9; else if (!ke[bi[2:0]][5]) bi <= bi + 1'b1; else st <= B1;
        end
        B1: begin a_ <= xa - bL; c_ <= bR - xa; d_ <= ya - bT; e_ <= bB - ya; st <= 6'd36; end
        6'd36: begin
            hret <= 1'b1; he <= ke[bi[2:0]][4:0]; bi <= bi + 1'b1;
            if (a_ <= 0 || c_ <= 0 || d_ <= 0 || e_ <= 0) st <= B0;
            else begin
                st <= H0;
                if (d_ <= a_ && d_ <= c_ && d_ <= e_) begin hv <= 1; hneg <= 1; ht <= bT; end
                else if (a_ <= c_ && a_ <= e_)        begin hv <= 0; hneg <= 1; ht <= bL; end
                else if (c_ <= e_)                    begin hv <= 0; hneg <= 0; ht <= bR; end
                else                                  begin hv <= 1; hneg <= 0; ht <= bB; end
            end
        end
        H0: begin hvn <= ht - (hv ? pya : pxa); hvt <= hv ? xa - pxa : ya - pya; st <= H1; end
        H1: begin
            if (ho[31]) begin if (-ho > $signed(impact)) impact <= -ho; hvn <= -hmd; end
            hvt <= hvt - (hvt >>> fs); st <= H2;
        end
        H2: begin
            if (hv) begin ya <= ht; pya <= ht - hvn; pxa <= xa - hvt; end
            else    begin xa <= ht; pxa <= ht - hvn; pya <= ya - hvt; end
            st <= hret ? B0 : L1;
        end
        L9: begin
            wex <= 1'b1; wep <= 1'b1; wa <= ia; dX <= xa; dY <= ya; dPX <= pxa; dPY <= pya;
            ia <= ia + 1'b1; ka <= (ka == NK - 1) ? 4'd0 : ka + 1'b1;
            st <= (ia + 1'b1 == np) ? NX : L0;
        end
        NX: begin
            ia <= 0; ka <= 0; ci <= 0; bod <= 0; base <= 0;
            if (it != 2'd2) begin it <= it + 1'b1; st <= C0; end
            else begin it <= 0; nstep <= nstep - 1'b1; st <= (nstep == 8'd1) ? IDLE : I0; end
        end
        default: st <= IDLE;
        endcase
        if (rst) begin st <= IDLE; wex <= 0; wep <= 0; impact <= 0; end
    end
endmodule
`default_nettype wire
