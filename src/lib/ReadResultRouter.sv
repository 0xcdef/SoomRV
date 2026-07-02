// Routes read results from banked memory back to the requesting port.
// Shared between CacheArbiter and CacheArbiter2.
// Pipelines the bank/port index for two cycles then selects the result.
module ReadResultRouter
#(
    parameter INPUT_PORTS = 4,
    parameter OUTPUT_PORTS = 2,
    parameter OUTPUT_BANKS = 4,
    parameter DATA_WIDTH = 32
)
(
    input wire clk,

    // Per-input-port: which bank was addressed and which output port was assigned
    input logic[OUTPUT_BANKS == 1 ? 0 : $clog2(OUTPUT_BANKS)-1:0] IN_bank[INPUT_PORTS-1:0],
    input logic[OUTPUT_PORTS == 1 ? 0 : $clog2(OUTPUT_PORTS)-1:0] IN_port[INPUT_PORTS-1:0],

    // Read data coming back from banks
    input logic[DATA_WIDTH-1:0] IN_portRData[OUTPUT_BANKS-1:0][OUTPUT_PORTS-1:0],

    // Routed read data per input port
    output logic[DATA_WIDTH-1:0] OUT_portRData[INPUT_PORTS-1:0]
);

typedef logic[OUTPUT_BANKS == 1 ? 0 : $clog2(OUTPUT_BANKS)-1:0] BankIdx;
typedef logic[OUTPUT_PORTS == 1 ? 0 : $clog2(OUTPUT_PORTS)-1:0] OutPortIdx;

typedef struct packed
{
    BankIdx bank;
    OutPortIdx port;
} ReadIdx;

ReadIdx readIdxs[1:0][INPUT_PORTS-1:0];

always_ff@(posedge clk) begin
    for (integer i = 0; i < INPUT_PORTS; i=i+1) begin
        readIdxs[0][i] <= ReadIdx'{bank: IN_bank[i], port: IN_port[i]};

        if (OUTPUT_BANKS == 1) readIdxs[0][i].bank <= 0;
        if (OUTPUT_PORTS == 1) readIdxs[0][i].port <= 0;
    end
    readIdxs[1] <= readIdxs[0];
end

always_comb begin
    for (integer i = 0; i < INPUT_PORTS; i=i+1) begin
        OUT_portRData[i] = IN_portRData[readIdxs[1][i].bank][readIdxs[1][i].port];
    end
end

endmodule
