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
        0b00000000010100000000000010010011, // 0x00  addi x1, x0, 5   -> x1 = 5
    0b00000000001000001000000010010011, // 0x04  addi x1, x1, 2   -> x1 = 7
    0b00000000000100001000000100110011, // 0x08  add  x2, x1, x1  -> x2 = 14
    0b01000000000100010000000110110011, // 0x0C  sub  x3, x2, x1  -> x3 = 7
    0b00000000001100010000001000110011, // 0x10  add  x4, x2, x3  -> x4 = 21
    0b00000000001100100100001010110011, // 0x14  xor  x5, x4, x3  -> x5 = 18
    0b00000000000100101001001100010011, // 0x18  slli x6, x5, 1   -> x6 = 36
    0b00000000010100110000001110110011, // 0x1C  add  x7, x6, x5  -> x7 = 54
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
    CPUcore core0 = CPUcore(1,31,probes);


    //Execution
    RunCommands(core0,l2cache,ram,8,probes.total_cycles);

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