// Sorts an array of micro-ops by their low-order sqN bits.
// This pattern is used in ROB and StoreQueue to re-order incoming
// uops into sequential program order before processing.
module UOpSort
#(
    parameter WIDTH = 4,
    parameter type UOP_T = R_UOp
)
(
    input UOP_T IN_uop[WIDTH-1:0],
    input logic[WIDTH-1:0] IN_valid,
    input SqN IN_sqN[WIDTH-1:0],
    output UOP_T OUT_sorted[WIDTH-1:0]
);

always_comb begin
    for (integer i = 0; i < WIDTH; i=i+1) begin
        OUT_sorted[i] = 'x;
        OUT_sorted[i].valid = 0;

        for (integer j = 0; j < WIDTH; j=j+1) begin
            if (IN_valid[j] && IN_sqN[j][$clog2(WIDTH)-1:0] == i[$clog2(WIDTH)-1:0]) begin
                OUT_sorted[i] = IN_uop[j];
            end
        end
    end
end

endmodule
