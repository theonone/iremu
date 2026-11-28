#include "cpu.hpp"

#include <chrono>
#include <iostream>
#include <thread>

#include "../../common/errors.hpp"
#include "vmState.hpp"

/*
potential optimizations:
1. fetch straight from physical memory. since the entire executable code (--X segment) is loaded
in one go, it is guaranteed that adjacent pages of vmem are adjacent in pmem. therefore, by
finding the offset once, we can translate virtual addresses into physical ones much more
efficiently (simple arithmetics instead of std::map lookups). that should save us a lot of CPU time

2. pre-decode instructions. once the source code is loaded into vmem, we can decode the
instructions ahead of time, which will be saving us time on each CPU iteration. decoded
instructions can be saved into an unordered_map of structs or something. however, the map might get
really large. process creation should be outsourced to an auxilliary thread, since this is heavy
work.
*/

// remember to call updateRsp in stack at the end of a cycle
CPUInterrupt CPU::run(ExecutionContext ctx, uint64_t n) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::cout << "running " << n << " CPU cycles on process " << ctx.pid << " thread " << ctx.tid
              << std::endl;

    for (uint64_t i = 0; i < n; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        std::cout << "running cycle " << i << std::endl;

        CPUInstruction instr = fetchAndDecode(ctx);
        ctx.stack.updateRsp(ctx.regs.rsp);
    }

    return {.reason = CPU_INT_CYCLES, .remaining = 0};
}

void CPU::init(VMState* vmState) { _vmState = vmState; }
