//this is a test environment for each cpu core
#include "src/RegisterFile.h"
#include<iostream>
#include<string>
#include<bitset>
#include<array>
#include "src/CPUcore.h"
#include <vector>
#include"src/Probe.h"


using namespace std;
void dumpSelectedReg(CPUcore core, int reg1_index, int reg2_index, int reg3_index) {
    cout<<"Reg "<<reg1_index<<" :"<<core.registerFile.read(reg1_index)<<endl;
    cout<<"Reg "<<reg2_index<<" :"<<core.registerFile.read(reg2_index)<<endl;
    cout<<"Reg "<<reg3_index<<" :"<<core.registerFile.read(reg3_index)<<endl;
}

bool preflight_check() { // This checks basic functions of the CPU before actual run
    Probe probes = Probe();
    RAM ram = RAM();
    L2Cache l2cache = L2Cache(ram);
    CPUcore core = CPUcore(0, 36, probes);

    const uint32_t commands[] = {
        0x02A00093, // addi x1, x0, 42
        0x00700113, // addi x2, x0, 7
        0x002081B3, // add  x3, x1, x2 = 49
        0x40208233, // sub  x4, x1, x2 = 35
        0x0020F2B3, // and  x5, x1, x2 = 2
        0x0020E333, // or   x6, x1, x2 = 47
        0x002093B3, // sll  x7, x1, x2 = 5376
        0x0020D433, // srl  x8, x1, x2 = 0
        0x00108493  // addi x9, x1, 1 = 43
    };
    const uint32_t expected[] = {42, 7, 49, 35, 2, 47, 5376, 0, 43};
    const int command_count = sizeof(commands) / sizeof(commands[0]);
    ram.loadCommands(commands, command_count);

    for (int cycle = 0; cycle < 100; ++cycle) {
        core.Step(l2cache, ram);
        if (core.pipeline_registers_read.IF_ID_register.valid == 0
            && core.pipeline_registers_read.ID_EX_register.valid == 0
            && core.pipeline_registers_read.EX_MEM_register.valid == 0
            && core.pipeline_registers_read.MEM_WB_register.valid == 0
            && core.program_counter.PC_value >= command_count * 4) {
            break;
        }
    }

    bool passed = true;
    cout<<endl<<endl;
    for (int i = 0; i < command_count; ++i) {
        const uint32_t actual = core.registerFile.read(i + 1);
        if (actual != expected[i]) {
            passed = false;
            cout << "[FAIL] x" << (i + 1) << " expected 0x" << hex << expected[i]
                 << ", got 0x" << actual << dec << endl;
        }
    }

    if (passed) {
        std::cout << R"(
            ***************************************
            *                                     *
            *   ****     ***     ****    ****     *
            *   *   *   *   *   *       *         *
            *   ****    *****    ***     ***      *
            *   *       *   *       *       *     *
            *   *       *   *   ****    ****      *
            *                                     *
            ***************************************
            )"<< std::endl;
        return true;
    }
    else {
        std::cout << R"(
            ***************************************
            *                                     *
            *   *****    ***    *****   *         *
            *   *       *   *     *     *         *
            *   ****    *****     *     *         *
            *   *       *   *     *     *         *
            *   *       *   *   *****   *****     *
            *                                     *
            ***************************************
            )" << std::endl;
        core.registerFile.dumpRawValue();
        return false;
    }
}

int RunCommands(CPUcore &core, L2Cache& l2cache, RAM &ram, int num_commands, int& total_cycles) {
    uint32_t commands[] = {
        0b00000000010000000000000011101111, // jal  x1, +4         x1 = PC + 4，继续执行下一条
        0b00000010100100000000001100010011, // addi x6, x0, 41
        0b00000000011100000000001110010011, // addi x7, x0, 7
        0b00001110011000001010111000100011, // sw   x6, 252(x1)    Forward: 向 0x100 写入 41
        0b00010000011100001010000000100011, // sw   x7, 256(x1)    Forward: 向 0x104 写入 7
        0b00001111110000001010000100000011, // lw   x2, 252(x1)    x2 = 41
        0b00000000000100010000000110010011, // addi x3, x2, 1      rs1 使用刚加载的 x2，预期 x3 = 42
        0b00010000000000001010001000000011, // lw   x4, 256(x1)    x4 = 7
        0b01000000010000000000001010110011, // sub  x5, x0, x4     rs2 使用刚加载的 x4，预期 x5 = -7
    };

    ram.loadCommands(commands, num_commands);

    for (int i=0;i<1000000;i++) {
        cout<<endl;
        cout<<"================================"<<endl;
        cout<<"->Cycle "<<i<<endl;
        core.Step(l2cache,ram);

        if (i != 0 and core.pipeline_registers_read.IF_ID_register.valid == 0
            and core.pipeline_registers_read.ID_EX_register.valid == 0
            and core.pipeline_registers_read.EX_MEM_register.valid == 0
            and core.pipeline_registers_read.MEM_WB_register.valid == 0) {
            total_cycles = i+1;
            break;
            }
    }
    core.registerFile.dumpRawValue();
    return total_cycles;
}

int main() {
    //preflight checkl
    if (preflight_check() == true) {
        cout<<"Press any key to proceed"<<endl;
        int a = 0;
        cin>>a;
        cout<<endl<<"SIMULATION STARTS HERE"<<endl;
    }
    else {
        return 0;
    }

    //component initialization
    Probe probes = Probe();
    RAM ram = RAM();
    L2Cache l2cache = L2Cache(ram);
    CPUcore core0 = CPUcore(1,35,probes);


    //Execution
    RunCommands(core0,l2cache,ram,9,probes.total_cycles);

    //Show statistics
    cout<<endl;
    cout<<"Statistics: "<<endl;
    cout<<"Total Cycles: "<<probes.total_cycles<<endl;
    cout<<"Retired instructions: "<<probes.retired_instructions<<endl;
    if (core0.branch_predictor.enable == 1) {
        cout<<"Branch Predictor Status: On"<<endl;
    }
    else {
        cout<<"Branch Predictor Status: Off"<<endl;
    }
    if (core0.set_associative_on == 1) {
        cout<<"Cache Mode: Set associative"<<endl;
    }
    else {cout<<"Cache Mode: Direct mapping"<<endl;}
    cout<<"Stall Count: "<<probes.stall_count<<endl;

    //code below are for debug purposes only
    // cout << unsigned(ram.readCell(4096))  << endl; // 0
    // cout << unsigned(ram.readCell(20480)) << endl; // 99
    // cout << unsigned(ram.readCell(36864)) << endl; // 0
    probes.calculate_BPA(1);
    probes.calculate_executed_BPA();
    probes.calculate_IPC();
    probes.calculate_CPI();
    probes.calculate_load_hit_count();
    probes.calculate_store_hit_count();
    probes.calculate_overall_hit();


}