#ifndef SIM_PROC_H
#define SIM_PROC_H

#include <cstdint>
#include <vector>

// --------- Processor parameters (given) ----------
typedef struct proc_params{
    unsigned long int rob_size;
    unsigned long int iq_size;
    unsigned long int width;
} proc_params;


// --------- Common constants ----------
constexpr int NUM_REGISTERS = 67;   // architectural registers r0 - r66


// --------- Core data structures ----------
struct Operand {
    int  value;            // can be register index or ROB tag during the pipeline stages
    bool is_tag;           // true if this is a ROB tag; false if this is ARF reg idx
    bool ready;
    int  origin_reg_value; // The initial register index value instead of the ROB tag
};

struct instruction_params {
    std::uint64_t PC;          // The program counter of the instruction(in hex);
    unsigned int  seq_no;      // Dynamic instruction count, starting from 0
    int           op_type;     // The operation type, either "0", "1", or "2"

    Operand dest;              // Destination register (or -1)
    Operand src1;              // First source register (or -1)
    Operand src2;              // Second source register (or -1)

    bool valid;                // True if this instruction is in the current register

    unsigned int FE_start_cycle;    // First cycle in Fetch
    unsigned int DE_start_cycle;    // First cycle in Decode
    unsigned int RN_start_cycle;    // First cycle in Rename
    unsigned int RR_start_cycle;    // First cycle in Register Read
    unsigned int DI_start_cycle;    // First cycle in Dispatch
    unsigned int IS_start_cycle;    // First cycle in Issue
    unsigned int EX_start_cycle;    // First cycle in Execute
    unsigned int WB_start_cycle;    // First cycle in Writeback
    unsigned int RT_start_cycle;    // First cycle in Retire
    unsigned int Finished_cycle;    // Last cycle in Retire
};

struct ROB_entry_params {
    int           tag;
    int           dst;
    bool          rdy;
    std::uint64_t pc;
    instruction_params INSTRUCTION;
};

struct RMT_entry_params {
    int  reg_idx;  // from 0 to 66
    bool valid;
    int  ROB_tag;
};

struct IQ_entry_params {
    bool valid;
    instruction_params INSTRUCTION;
};

struct EX_entry_params {
    bool valid;
    int  remaining_cycles;      // The execution latency
    instruction_params INSTRUCTION;
};


// --------- Class declarations ----------
class ExecuteList {
public:
    unsigned int size;
    std::vector<EX_entry_params> EX_entry_list;

    explicit ExecuteList(unsigned long int input_size);

    bool has_enough_free_entries(unsigned int num_entries_needed);
    bool is_empty() const;
};

class IssueQueue {
public:
    unsigned int size;
    std::vector<IQ_entry_params> IQ_entry_list;

    explicit IssueQueue(unsigned long int input_size);

    bool has_enough_free_entries(unsigned int num_entries_needed);
    bool is_IQ_entry_ready(const IQ_entry_params &entry);
    void Wakeup_source_operand(int tag_to_be_wakeup);
    bool is_empty() const;
};

class RenameMapTable {
public:
    int size;
    std::vector<RMT_entry_params> RMT_entry_list;

    explicit RenameMapTable(int input_size);

    void print_RMT_info();
};

class Reorder_buffer {
public:
    unsigned int size;
    unsigned int head, tail;
    unsigned int num_entries;   // number of valid entries in the ROB
    std::vector<ROB_entry_params> ROB_entry_list;

    explicit Reorder_buffer(unsigned long int input_size);

    void increment_head();
    void increment_tail();
    bool has_enough_free_entries(unsigned int num_entries_needed);
    bool is_empty() const;

    void print_retired_inst_info();
    void print_ROB_info();
};

class Pipeline_Register {
public:
    unsigned int size;
    std::vector<instruction_params> INSTRUCTIONS;

    explicit Pipeline_Register(unsigned int input_size);

    bool is_empty() const;
    void Wakeup_source_operand(int tag_to_be_wakeup);
};



// --------- Stage function declarations ----------
bool Advance_Cycle(unsigned int &Cycle,
                   bool trace_depleted,
                   const Pipeline_Register &DE,
                   const Pipeline_Register &RN,
                   const Pipeline_Register &RR,
                   const Pipeline_Register &DI,
                   const IssueQueue       &IQ,
                   const ExecuteList      &EX,
                   const Pipeline_Register &WB,
                   const Reorder_buffer   &ROB);

void Fetch(FILE *FP, Pipeline_Register &DE, const unsigned int &Cycle,
           unsigned int &line_number, bool &trace_depleted);

void Decode(Pipeline_Register &DE, Pipeline_Register &RN, const unsigned int &Cycle);

void Rename(Pipeline_Register &RN, Pipeline_Register &RR,
            Reorder_buffer &ROB, RenameMapTable &RMT, const unsigned int &Cycle);

void RegRead(Pipeline_Register &RR, Pipeline_Register &DI,
             Reorder_buffer &ROB, const unsigned int &Cycle);

void Dispatch(Pipeline_Register &DI, IssueQueue &IQ, const unsigned int &Cycle);

void Issue(IssueQueue &IQ, ExecuteList &execute_list, const unsigned int &Cycle);

void Execute(IssueQueue &IQ, Pipeline_Register &DI, Pipeline_Register &RR,
             ExecuteList &execute_list, Pipeline_Register &WB, const unsigned int &Cycle);

void Writeback(Pipeline_Register &WB, Reorder_buffer &ROB, const unsigned int &Cycle);

void Retire(Reorder_buffer &ROB, RenameMapTable &RMT,
            const unsigned int &Cycle, unsigned int WIDTH);

#endif // SIM_PROC_H
