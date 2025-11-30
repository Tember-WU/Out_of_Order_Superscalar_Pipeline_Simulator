#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "sim_proc.h"
#include <iostream>
#include <vector>
#include <iomanip>

using namespace std;


// ================= ExecuteList =================
ExecuteList::ExecuteList(unsigned long int input_size) : size(input_size){
    EX_entry_list.resize(size);
    for(int i=0; i<(int)EX_entry_list.size(); i++){
        EX_entry_list[i].valid = false;
    }
}

bool ExecuteList::has_enough_free_entries(unsigned int num_entries_needed){
    unsigned int num_free_entries = 0;
    for(int i=0; i<(int)EX_entry_list.size(); i++){
        if(EX_entry_list[i].valid == false){
            num_free_entries ++;
            if(num_free_entries >= num_entries_needed){
                return true;
            }
        }
    }
    return false;
}

bool ExecuteList::is_empty() const {
    for (const auto &e : EX_entry_list){
        if (e.valid) return false;
    }
    return true;
}



// ================= IssueQueue =================
IssueQueue::IssueQueue(unsigned long int input_size) : size(input_size){
    IQ_entry_list.resize(size);
    for(int i=0; i<(int)IQ_entry_list.size(); i++){
        IQ_entry_list[i].valid = false;
    }
}

bool IssueQueue::has_enough_free_entries(unsigned int num_entries_needed){
    unsigned int num_free_entries = 0;
    for(int i=0; i<(int)IQ_entry_list.size(); i++){
        if(IQ_entry_list[i].valid == false){
            num_free_entries ++;
            if(num_free_entries >= num_entries_needed){
                return true;
            }
        }
    }
    return false;
}

bool IssueQueue::is_IQ_entry_ready(const IQ_entry_params &entry){
    if (!entry.valid) return false;

    if(entry.INSTRUCTION.src1.ready && entry.INSTRUCTION.src2.ready){
        return true;
    }

    return false;
}


void IssueQueue::Wakeup_source_operand(int tag_to_be_wakeup){
    for (auto &e : IQ_entry_list) {
        if (!e.valid) continue;
        auto &op1 = e.INSTRUCTION.src1;
        auto &op2 = e.INSTRUCTION.src2;
        if (op1.is_tag && op1.value == tag_to_be_wakeup) op1.ready = true;
        if (op2.is_tag && op2.value == tag_to_be_wakeup) op2.ready = true;
    }
}

bool IssueQueue::is_empty() const {
    for (const auto &e : IQ_entry_list){   
        if (e.valid) return false;
    }
    return true;
}




// ================= RenameMapTable =================
RenameMapTable::RenameMapTable(int input_size) : size(input_size){
    RMT_entry_list.resize(size);
    for(int i=0; i<(int)RMT_entry_list.size(); i++){
        RMT_entry_list[i].reg_idx = i;
        RMT_entry_list[i].valid = false;
        RMT_entry_list[i].ROB_tag = -1;
    }
}

void RenameMapTable::print_RMT_info(){
    printf("RMT_idx\tvalid\tROB_tag\n");
    for(int i=0; i<(int)RMT_entry_list.size(); i++){
        printf("%d\t", RMT_entry_list[i].reg_idx);
        if(RMT_entry_list[i].valid == true){
            printf("1\t");
        }else{
            printf("0\t");
        }
        printf("%d\n", RMT_entry_list[i].ROB_tag);
    }
}





// ================= Reorder_buffer =================
Reorder_buffer::Reorder_buffer(unsigned long int input_size) : size(input_size){
    ROB_entry_list.resize(size);
    for(int i=0; i<(int)ROB_entry_list.size(); i++){
        ROB_entry_list[i].tag = i;      // ROB tag is from 0 to size-1
        ROB_entry_list[i].dst = -1;     // -1 means this entry has no destination, otherwise range from 0 - 66
        ROB_entry_list[i].rdy = false;  // false is not ready, true is ready
        ROB_entry_list[i].pc = 0;       // doesn't matter for this project
    }
    num_entries = 0;
    head = 0;   // initialize the head to zero
    tail = 0;   // initialize the tail to zero
}

void Reorder_buffer::increment_head(){
    if(head == size-1){
        head = 0;
    }else{
        head++;
    }
}

void Reorder_buffer::increment_tail(){
    if(tail == size-1){
        tail = 0;
    }else{
        tail++;
    }
}

bool Reorder_buffer::has_enough_free_entries(unsigned int num_entries_needed){
    unsigned int free_entries = size - num_entries;
    return free_entries >= num_entries_needed;
}

bool Reorder_buffer::is_empty() const {
    return num_entries == 0;
}

void Reorder_buffer::print_retired_inst_info(){
    printf("%u ",ROB_entry_list[head].INSTRUCTION.seq_no);
    printf("fu{%d} ",ROB_entry_list[head].INSTRUCTION.op_type);
    printf("src{%d,%d} ",ROB_entry_list[head].INSTRUCTION.src1.origin_reg_value, ROB_entry_list[head].INSTRUCTION.src2.origin_reg_value);
    printf("dst{%d} ",ROB_entry_list[head].INSTRUCTION.dest.origin_reg_value);
    unsigned int FE_duration = ROB_entry_list[head].INSTRUCTION.DE_start_cycle - ROB_entry_list[head].INSTRUCTION.FE_start_cycle;
    unsigned int DE_duration = ROB_entry_list[head].INSTRUCTION.RN_start_cycle - ROB_entry_list[head].INSTRUCTION.DE_start_cycle;
    unsigned int RN_duration = ROB_entry_list[head].INSTRUCTION.RR_start_cycle - ROB_entry_list[head].INSTRUCTION.RN_start_cycle;
    unsigned int RR_duration = ROB_entry_list[head].INSTRUCTION.DI_start_cycle - ROB_entry_list[head].INSTRUCTION.RR_start_cycle;
    unsigned int DI_duration = ROB_entry_list[head].INSTRUCTION.IS_start_cycle - ROB_entry_list[head].INSTRUCTION.DI_start_cycle;
    unsigned int IS_duration = ROB_entry_list[head].INSTRUCTION.EX_start_cycle - ROB_entry_list[head].INSTRUCTION.IS_start_cycle;
    unsigned int EX_duration = ROB_entry_list[head].INSTRUCTION.WB_start_cycle - ROB_entry_list[head].INSTRUCTION.EX_start_cycle;
    unsigned int WB_duration = ROB_entry_list[head].INSTRUCTION.RT_start_cycle - ROB_entry_list[head].INSTRUCTION.WB_start_cycle;
    unsigned int RT_duration = ROB_entry_list[head].INSTRUCTION.Finished_cycle - ROB_entry_list[head].INSTRUCTION.RT_start_cycle;
    printf("FE{%u,%u} ",ROB_entry_list[head].INSTRUCTION.FE_start_cycle, FE_duration);
    printf("DE{%u,%u} ",ROB_entry_list[head].INSTRUCTION.DE_start_cycle, DE_duration);
    printf("RN{%u,%u} ",ROB_entry_list[head].INSTRUCTION.RN_start_cycle, RN_duration);
    printf("RR{%u,%u} ",ROB_entry_list[head].INSTRUCTION.RR_start_cycle, RR_duration);
    printf("DI{%u,%u} ",ROB_entry_list[head].INSTRUCTION.DI_start_cycle, DI_duration);
    printf("IS{%u,%u} ",ROB_entry_list[head].INSTRUCTION.IS_start_cycle, IS_duration);
    printf("EX{%u,%u} ",ROB_entry_list[head].INSTRUCTION.EX_start_cycle, EX_duration);
    printf("WB{%u,%u} ",ROB_entry_list[head].INSTRUCTION.WB_start_cycle, WB_duration);
    printf("RT{%u,%u} ",ROB_entry_list[head].INSTRUCTION.RT_start_cycle, RT_duration);
    printf("\n");
}

void Reorder_buffer::print_ROB_info(){
    printf("tag\tdst\trdy\tpc\n");
    for(int i=0; i<(int)ROB_entry_list.size(); i++){
        printf("%d\t%d\t", ROB_entry_list[i].tag, ROB_entry_list[i].dst);
        if(ROB_entry_list[i].rdy == true){
            printf("1\t");
        }else{
            printf("0\t");
        }
        printf("%lx\n", ROB_entry_list[i].pc);
    }
}







// ================= Pipeline_Register =================
Pipeline_Register::Pipeline_Register(unsigned int input_size) : size(input_size){
    INSTRUCTIONS.resize(size);
    for(int i=0; i<(int)INSTRUCTIONS.size(); i++){
        INSTRUCTIONS[i].valid = false;          // Initilize all valid to false means this register is currently empty.
    }
}

// Empty is the condition for all instructions within the register (especially for DE register)
bool Pipeline_Register::is_empty() const{
    for(int i=0; i<(int)INSTRUCTIONS.size(); i++){
        if(INSTRUCTIONS[i].valid == true){
            return false;
        }
    }
    return true;
}

void Pipeline_Register::Wakeup_source_operand(int tag_to_be_wakeup){
    for (auto &inst : INSTRUCTIONS) {
        if (!inst.valid) continue;
        auto &op1 = inst.src1;
        auto &op2 = inst.src2;
        if (op1.is_tag && op1.value == tag_to_be_wakeup) op1.ready = true;
        if (op2.is_tag && op2.value == tag_to_be_wakeup) op2.ready = true;
    }
}





// ================= Pipeline control / stages =================
/*
Advance_Cycle() performs several functions.
    First, it advances the simulator cycle.
    Second, when it becomes known that the pipeline is empty AND the trace is depleted, the function returns “false” to terminate the loop. 
*/
bool Advance_Cycle(unsigned int &Cycle,
                   bool trace_depleted,
                   const Pipeline_Register &DE,
                   const Pipeline_Register &RN,
                   const Pipeline_Register &RR,
                   const Pipeline_Register &DI,
                   const IssueQueue       &IQ,
                   const ExecuteList      &EX,
                   const Pipeline_Register &WB,
                   const Reorder_buffer   &ROB)
{
    Cycle ++;   //First, it advances the simulator cycle.
    
    // Second, when it becomes known that the pipeline is empty AND the trace is depleted, the function returns “false” to terminate the loop. 
    if (!trace_depleted) return true;
    bool pipeline_empty = DE.is_empty() && RN.is_empty() && RR.is_empty() &&
                          DI.is_empty() && IQ.is_empty() && EX.is_empty() &&
                          WB.is_empty() && ROB.is_empty();

    return !pipeline_empty;
}


/*
Do nothing if either (1) there are no more instructions in the trace file or
                     (2) DE is not empty (cannot accept a new decode bundle). 

If there are more instructions in the trace file and if DE is empty (can accept 
a new decode bundle), then fetch up to WIDTH instructions from the trace file 
into DE. Fewer than WIDTH instructions will be fetched only if the trace file 
has fewer than WIDTH instructions left.  
*/
void Fetch(FILE *FP, Pipeline_Register &DE, const unsigned int &Cycle, unsigned int &line_number, bool &trace_depleted){
    uint64_t pc;
    int op_type, dest, src1, src2;

    if(!DE.is_empty() || trace_depleted){
        return;
    }else{
        for(int i=0; i<(int)DE.INSTRUCTIONS.size(); i++){
            if(fscanf(FP, "%lx %d %d %d %d", &pc, &op_type, &dest, &src1, &src2) != EOF){
                DE.INSTRUCTIONS[i].PC = pc;
                DE.INSTRUCTIONS[i].seq_no = line_number;
                line_number ++;
                DE.INSTRUCTIONS[i].op_type = op_type;
                DE.INSTRUCTIONS[i].dest = {dest, false, false, dest};
                DE.INSTRUCTIONS[i].src1 = {src1, false, false, src1};
                DE.INSTRUCTIONS[i].src2 = {src2, false, false, src2};
                DE.INSTRUCTIONS[i].FE_start_cycle = Cycle;
                DE.INSTRUCTIONS[i].DE_start_cycle = Cycle+1;
                DE.INSTRUCTIONS[i].valid = true;
            }else{
                trace_depleted = true;
                return;
            }
        }
    }
}


/*
If DE contains a decode bundle: 
    If RN is not empty (cannot accept a new rename bundle), then do nothing. 
    If RN is empty (can accept a new rename bundle), then advance the decode bundle from DE to RN. 
*/
void Decode(Pipeline_Register &DE, Pipeline_Register &RN, const unsigned int &Cycle){
    // If DE is empty(has no any instruction) or RN is not empty(has one or more instructions), do nothing
    if (DE.is_empty() || !RN.is_empty()) {
        return;
    }

    // Now: DE has at least one instruction and RN is empty, so transfer the decode bundle from DE to RN
    for(int i=0; i<(int)RN.INSTRUCTIONS.size(); i++){
        if (DE.INSTRUCTIONS[i].valid){          // This slot has the real valid instruction
            RN.INSTRUCTIONS[i] = DE.INSTRUCTIONS[i];
            RN.INSTRUCTIONS[i].RN_start_cycle = Cycle+1;
            RN.INSTRUCTIONS[i].valid = true;
            DE.INSTRUCTIONS[i].valid = false;
        }else{
            RN.INSTRUCTIONS[i].valid = false;   // This slot in DE is invalid so it should also be invalid in RN
        }

    }
}


/*
If RN contains a rename bundle:
    If either RR is not empty (cannot accept a new register-read bundle) or the ROB does not have enough free entries to accept the entire rename bundle, then do nothing. 
    If RR is empty (can accept a new register-read bundle) and the ROB has enough free entries to accept the entire rename bundle, then process (see below) the rename bundle and advance it from RN to RR. 

Apply your learning from the class lectures/notes on the steps for renaming: 
    (1) allocate an entry in the ROB for the instruction, 
    (2) rename its source registers, and 
    (3) rename its destination register (if it has one). 
Note that the rename bundle must be renamed in program order (fortunately the instructions in the rename bundle are in program order).
*/
void Rename(Pipeline_Register &RN, Pipeline_Register &RR, Reorder_buffer &ROB, RenameMapTable &RMT, const unsigned int &Cycle){
    if (RN.is_empty()) return;  // RN contains no instructions, do nothing

    if (!RR.is_empty()) return; // RR is not empty(cannot accept a new register-read bundle), do nothing

    // count how much valid instructions in current RN
    unsigned int bundle_size = 0;
    for (int i = 0; i < (int)RN.INSTRUCTIONS.size(); i++) {
        if (RN.INSTRUCTIONS[i].valid) {
            bundle_size++;
        }
    }
    if (bundle_size == 0) {
        return;
    }

    // ROB has to contain at least "bundle_size" free entries
    if (!ROB.has_enough_free_entries(bundle_size)) {
        return;
    }

    for(int i=0; i<(int)RN.INSTRUCTIONS.size(); i++){
        // This slot in RN is invalid, so it should also be invalid in RR
        if (!RN.INSTRUCTIONS[i].valid) {
            RR.INSTRUCTIONS[i].valid = false;
            continue;
        }

        // (1) allocate an entry in the ROB for the instruction
        ROB.ROB_entry_list[ROB.tail].dst = RN.INSTRUCTIONS[i].dest.value;
        ROB.ROB_entry_list[ROB.tail].rdy = false;
        ROB.ROB_entry_list[ROB.tail].pc = RN.INSTRUCTIONS[i].PC;

        // (2) rename its source registers
        if(RN.INSTRUCTIONS[i].src1.value != -1 && RMT.RMT_entry_list[RN.INSTRUCTIONS[i].src1.value].valid){
            RN.INSTRUCTIONS[i].src1.value = RMT.RMT_entry_list[RN.INSTRUCTIONS[i].src1.value].ROB_tag;
            RN.INSTRUCTIONS[i].src1.is_tag = true;
        }
        if(RN.INSTRUCTIONS[i].src2.value != -1 && RMT.RMT_entry_list[RN.INSTRUCTIONS[i].src2.value].valid){
            RN.INSTRUCTIONS[i].src2.value = RMT.RMT_entry_list[RN.INSTRUCTIONS[i].src2.value].ROB_tag;
            RN.INSTRUCTIONS[i].src2.is_tag = true;
        }

        // (3) rename its destination register (if it has one)
        if(RN.INSTRUCTIONS[i].dest.value != -1){
            // update RMT
            RMT.RMT_entry_list[RN.INSTRUCTIONS[i].dest.value].valid = true;
            RMT.RMT_entry_list[RN.INSTRUCTIONS[i].dest.value].ROB_tag = ROB.ROB_entry_list[ROB.tail].tag;
        }
        RN.INSTRUCTIONS[i].dest.value = ROB.ROB_entry_list[ROB.tail].tag;
        RN.INSTRUCTIONS[i].dest.is_tag = true;

        // increment tail
        ROB.increment_tail();
        ROB.num_entries++;

        RR.INSTRUCTIONS[i] = RN.INSTRUCTIONS[i];
        RR.INSTRUCTIONS[i].RR_start_cycle = Cycle+1;

        RR.INSTRUCTIONS[i].valid = true;
        RN.INSTRUCTIONS[i].valid = false;
    }
}


/*
If RR contains a register-read bundle:
    If DI is not empty (cannot accept a new dispatch bundle), then do nothing. 
    If DI is empty (can accept a new dispatch bundle), then process (see below) the register-read bundle and advance it from RR to DI. 

Since values are not explicitly modeled, the sole purpose of the Register Read stage is to ascertain the readiness of 
the renamed source operands. Apply your learning from the class lectures/notes on this topic.

Also take care that producers in their last cycle of execution wakeup dependent operands not just in the IQ, but also in 
two other stages including RegRead() (this is required to avoid deadlock). See Execute() description above. 
*/
void RegRead(Pipeline_Register &RR, Pipeline_Register &DI, Reorder_buffer &ROB, const unsigned int &Cycle){
    if (RR.is_empty()) return;
    if (!DI.is_empty()) return;

    for(int i=0; i<(int)DI.INSTRUCTIONS.size(); i++){
        if (!RR.INSTRUCTIONS[i].valid) {
            DI.INSTRUCTIONS[i].valid = false;
            continue;
        }

        // --------- check readiness for src1 ----------
        if(RR.INSTRUCTIONS[i].src1.value == -1){            // This is an immediate value, so it is ready
            RR.INSTRUCTIONS[i].src1.ready = true;
        }else if(RR.INSTRUCTIONS[i].src1.is_tag == false){  // This operand is in the ARF so it is ready
            RR.INSTRUCTIONS[i].src1.ready = true;
        }else{                                              // This operand is in the ROB, so check the ROB entry for the ready bit           
            if(ROB.ROB_entry_list[RR.INSTRUCTIONS[i].src1.value].rdy == true){
                RR.INSTRUCTIONS[i].src1.ready = true;
            }
        }

        // --------- check readiness for src2 ----------
        if(RR.INSTRUCTIONS[i].src2.value == -1){            // This is an immediate value, so it is ready
            RR.INSTRUCTIONS[i].src2.ready = true;
        }else if(RR.INSTRUCTIONS[i].src2.is_tag == false){  // This operand is in the ARF so it is ready
            RR.INSTRUCTIONS[i].src2.ready = true;
        }else{                                              // This operand is in the ROB, so check the ROB entry for the ready bit           
            if(ROB.ROB_entry_list[RR.INSTRUCTIONS[i].src2.value].rdy == true){
                RR.INSTRUCTIONS[i].src2.ready = true;
            }
        }

        // then transfer the instruction from register RR to DI
        DI.INSTRUCTIONS[i] = RR.INSTRUCTIONS[i];
        DI.INSTRUCTIONS[i].DI_start_cycle = Cycle+1;
        DI.INSTRUCTIONS[i].valid = true;
        RR.INSTRUCTIONS[i].valid = false;
    }
}


/*
If DI contains a dispatch bundle:
    If the number of free IQ entries is less than the size of the dispatch bundle in DI, then do nothing.
    If the number of free IQ entries is greater than or equal to the size of the dispatch bundle in DI, then dispatch all instructions from DI to the IQ.
*/
void Dispatch(Pipeline_Register &DI, IssueQueue &IQ, const unsigned int &Cycle){
    if (DI.is_empty()) return;

    unsigned int bundle_size = 0;
    for (int i = 0; i < (int)DI.INSTRUCTIONS.size(); i++) {
        if (DI.INSTRUCTIONS[i].valid) {
            bundle_size++;
        }
    }
    if (bundle_size == 0) return;

    if (!IQ.has_enough_free_entries(bundle_size)) return;

    for(int i=0; i<(int)DI.INSTRUCTIONS.size(); i++){
        if (!DI.INSTRUCTIONS[i].valid) continue;

        for(int IQ_idx=0; IQ_idx<(int)IQ.IQ_entry_list.size(); IQ_idx++){
            if(!IQ.IQ_entry_list[IQ_idx].valid){    // find the first free entry in the IQ list
                IQ.IQ_entry_list[IQ_idx].INSTRUCTION = DI.INSTRUCTIONS[i];
                IQ.IQ_entry_list[IQ_idx].INSTRUCTION.IS_start_cycle = Cycle+1;
                IQ.IQ_entry_list[IQ_idx].valid = true;
                DI.INSTRUCTIONS[i].valid = false;
                break;
            }
        }
    }
}


/*
Issue up to WIDTH oldest instructions from the IQ. (One approach to implement oldest-first issuing, is to make multiple 
passes through the IQ, each time finding the next oldest ready instruction and then issuing it. One way to annotate the 
age of an instruction is to assign an incrementing sequence number to each instruction as it is fetched from the trace file.) 

To issue an instruction: 
    1) Remove the instruction from the IQ. 
    2) Add the instruction to the execute_list. Set a timer for the instruction in the execute_list that will allow you to model its execution latency. 
*/
void Issue(IssueQueue &IQ, ExecuteList &execute_list, const unsigned int &Cycle){
    int WIDTH = execute_list.size / 5;      // The maximum number of instructions that this cycle can issue
    int issued_entry = 0;                   // The number of instructions that this cycle have issued

    while(issued_entry < WIDTH){
        int best_idx = -1;
        unsigned int best_seq = 0;   // seq_no of the oldest ready instruction founded

        // Pass through the IQ to find an oldest ready instruction
        for (int i = 0; i < (int)IQ.IQ_entry_list.size(); i++) {
            auto &entry = IQ.IQ_entry_list[i];
            if (!IQ.is_IQ_entry_ready(entry)) continue;

            unsigned int seq = entry.INSTRUCTION.seq_no;
            if (best_idx == -1 || seq < best_seq) {
                best_idx = i;
                best_seq = seq;
            }
        }

        // Didn't find any ready instruction is this pass -> end of the of this issue stage
        if (best_idx == -1) {
            break;
        }

        // Found the oldest ready instruction: IQ.IQ_entry_list[best_idx].INSTRUCTION
        auto &inst = IQ.IQ_entry_list[best_idx].INSTRUCTION;

        // Find a free entry in the execute_list
        int ex_idx = -1;
        for (int j = 0; j < (int)execute_list.EX_entry_list.size(); j++) {
            if (!execute_list.EX_entry_list[j].valid) {
                ex_idx = j;
                break;
            }
        }
        if (ex_idx == -1) {
            cout << "execute_list is full" << endl;
            break;
        }

        execute_list.EX_entry_list[ex_idx].INSTRUCTION = inst;
        execute_list.EX_entry_list[ex_idx].INSTRUCTION.EX_start_cycle = Cycle+1;
        if(inst.op_type == 0){
            execute_list.EX_entry_list[ex_idx].remaining_cycles = 1;
        }else if(inst.op_type == 1){
            execute_list.EX_entry_list[ex_idx].remaining_cycles = 2;
        }else if(inst.op_type == 2){
            execute_list.EX_entry_list[ex_idx].remaining_cycles = 5;
        }
        execute_list.EX_entry_list[ex_idx].valid = true;
        IQ.IQ_entry_list[best_idx].valid = false;
        issued_entry++;
    }
    // printf("Cycle: %u, instruction within regiser EX:\n", Cycle);
    // execute_list.print_inst_info();
}


/*
From the execute_list, check for instructions that are finishing execution this cycle, and:
    1) Remove the instruction from the execute_list.
    2) Add the instruction to WB.
    3) Wakeup dependent instructions (set their source operand ready flags) in the IQ, DI (the dispatch bundle), and RR (the register-read bundle).
*/
void Execute(IssueQueue &IQ, Pipeline_Register &DI, Pipeline_Register &RR, ExecuteList &execute_list, Pipeline_Register &WB, const unsigned int &Cycle){
    for(int i=0; i<(int)execute_list.EX_entry_list.size(); i++){
        if(execute_list.EX_entry_list[i].valid == true){
            execute_list.EX_entry_list[i].remaining_cycles --;
            if(execute_list.EX_entry_list[i].remaining_cycles == 0){        // This instruction is finishing execution this cycle;
                // 1) Remove the instruction from the execute_list
                execute_list.EX_entry_list[i].valid = false;

                // 2) Add the instruction to WB
                for(int j=0; j<(int)WB.INSTRUCTIONS.size(); j++){
                    if(WB.INSTRUCTIONS[j].valid == false){
                        WB.INSTRUCTIONS[j] = execute_list.EX_entry_list[i].INSTRUCTION;
                        WB.INSTRUCTIONS[j].WB_start_cycle = Cycle+1;
                        WB.INSTRUCTIONS[j].valid = true;
                        break;
                    }
                }

                // 3) Wakeup dependent instructions
                int tag_to_be_wakeup = execute_list.EX_entry_list[i].INSTRUCTION.dest.value;
                IQ.Wakeup_source_operand(tag_to_be_wakeup);
                DI.Wakeup_source_operand(tag_to_be_wakeup);
                RR.Wakeup_source_operand(tag_to_be_wakeup);
            }
        }
    }
}


/*
Process the writeback bundle in WB:
    For each instruction in WB, mark the instruction as “ready” in its entry in the ROB.
*/
void Writeback(Pipeline_Register &WB, Reorder_buffer &ROB, const unsigned int &Cycle){
    for(int i=0; i<(int)WB.INSTRUCTIONS.size(); i++){
        if(WB.INSTRUCTIONS[i].valid){
            int tag_to_write = WB.INSTRUCTIONS[i].dest.value;
            for(int j=0; j<(int)ROB.ROB_entry_list.size(); j++){
                if(ROB.ROB_entry_list[j].tag == tag_to_write){
                    ROB.ROB_entry_list[j].rdy = true;
                    ROB.ROB_entry_list[j].INSTRUCTION = WB.INSTRUCTIONS[i];
                    ROB.ROB_entry_list[j].INSTRUCTION.RT_start_cycle = Cycle+1;
                    WB.INSTRUCTIONS[i].valid = false;
                }
            }
        }
    }
}


/*
Retire up to WIDTH consecutive “ready” instructions from the head of the ROB.
*/
void Retire(Reorder_buffer &ROB, RenameMapTable &RMT, const unsigned int &Cycle, unsigned int WIDTH){
    unsigned int retired_entry = 0;

    while(retired_entry < WIDTH){
        if (ROB.is_empty()) {
            break;
        }
        if (!ROB.ROB_entry_list[ROB.head].rdy) {
            break;
        }

        if(ROB.ROB_entry_list[ROB.head].rdy == true){
            // 1) Set ARF value 

            // 2) Check for RMT and reset it when necessary
            int ready_ROB_tag = ROB.ROB_entry_list[ROB.head].tag;
            for(int i=0; i<(int)RMT.RMT_entry_list.size(); i++){
                if(RMT.RMT_entry_list[i].valid == false) continue;
                if(RMT.RMT_entry_list[i].ROB_tag == ready_ROB_tag){
                    RMT.RMT_entry_list[i].valid = false;
                    break;
                }
            }

            ROB.ROB_entry_list[ROB.head].INSTRUCTION.Finished_cycle = Cycle+1;
            ROB.print_retired_inst_info();      // print out the instruction's information

            // 3) increment the head
            ROB.increment_head();
            ROB.num_entries--;
            retired_entry ++;
        }
    }
}

/*  argc holds the number of command line arguments
    argv[] holds the commands themselves

    Example:-
    sim 256 32 4 gcc_trace.txt
    argc = 5
    argv[0] = "sim"
    argv[1] = "256"
    argv[2] = "32"
    ... and so on
*/
int main (int argc, char* argv[])
{
    FILE *FP;               // File handler
    char *trace_file;       // Variable that holds trace file name;
    proc_params params;       // look at sim_bp.h header file for the the definition of struct proc_params
    // int op_type, dest, src1, src2;  // Variables are read from trace file
    // uint64_t pc; // Variable holds the pc read from input file
    
    if (argc != 5)
    {
        printf("Error: Wrong number of inputs:%d\n", argc-1);
        exit(EXIT_FAILURE);
    }
    
    params.rob_size     = strtoul(argv[1], NULL, 10);
    params.iq_size      = strtoul(argv[2], NULL, 10);
    params.width        = strtoul(argv[3], NULL, 10);
    trace_file          = argv[4];
    // printf("rob_size:%lu "
    //         "iq_size:%lu "
    //         "width:%lu "
    //         "tracefile:%s\n", params.rob_size, params.iq_size, params.width, trace_file);
    // Open trace_file in read mode
    FP = fopen(trace_file, "r");
    if(FP == NULL)
    {
        // Throw error and exit if fopen() failed
        printf("Error: Unable to open file %s\n", trace_file);
        exit(EXIT_FAILURE);
    }

    bool trace_depleted = false;
    unsigned int line_number = 0;   // seq_no of each instrction
    unsigned int Cycle = 0;
    Pipeline_Register DE(params.width);
    Pipeline_Register RN(params.width);
    Pipeline_Register RR(params.width);
    Pipeline_Register DI(params.width);
    Reorder_buffer ROB(params.rob_size);
    RenameMapTable RMT(NUM_REGISTERS);
    IssueQueue IQ(params.iq_size);
    ExecuteList execute_list(params.width * 5);
    Pipeline_Register WB(params.width * 5);


    do {
        Retire(ROB, RMT, Cycle, params.width);

        Writeback(WB, ROB, Cycle);

        Execute(IQ, DI, RR, execute_list, WB, Cycle);

        Issue(IQ, execute_list, Cycle);

        Dispatch(DI, IQ, Cycle);

        RegRead(RR, DI, ROB, Cycle);

        Rename(RN, RR, ROB, RMT, Cycle);

        Decode(DE, RN, Cycle);

        Fetch(FP, DE, Cycle, line_number, trace_depleted);

    } while(Advance_Cycle(Cycle,trace_depleted, DE, RN, RR, DI, IQ, execute_list, WB, ROB));


    float IPC = (float)line_number / (float)Cycle;
    cout << "# === Simulator Command =========" << endl;
    cout << "# " << argv[0] << " " << argv[1] << " " << argv[2] << " " << argv[3] << " " << argv[4] << endl;
    cout << "# === Processor Configuration ===" << endl;
    cout << "# ROB_SIZE = " << params.rob_size << endl;
    cout << "# IQ_SIZE  = " << params.iq_size << endl;
    cout << "# WIDTH    = " << params.width << endl;
    cout << "# === Simulation Results ========" << endl;
    cout << "# Dynamic Instruction Count    = " << line_number << endl;
    cout << "# Cycles                       = " << Cycle << endl;
    cout << "# Instructions Per Cycle (IPC) = " << fixed << setprecision(2) << IPC << endl;


    return 0;
}
