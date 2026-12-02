#ifndef LEGV8_DECODER_H
#define LEGV8_DECODER_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    FORMAT_UNKNOWN,
    FORMAT_R,
    FORMAT_I,
    FORMAT_D,
    FORMAT_B,
    FORMAT_CB,
    FORMAT_IM,
    FORMAT_IW
} Format;

typedef enum {
    OPCODE_UNKNOWN,
    OPCODE_ADD,
    OPCODE_ADDI,
    OPCODE_AND,
    OPCODE_ANDI,
    OPCODE_B,
    OPCODE_BCOND,
    OPCODE_BL,
    OPCODE_BR,
    OPCODE_CBNZ,
    OPCODE_CBZ,
    OPCODE_EOR,
    OPCODE_EORI,
    OPCODE_LDUR,
    OPCODE_LSL,
    OPCODE_LSR,
    OPCODE_ORR,
    OPCODE_ORRI,
    OPCODE_STUR,
    OPCODE_SUB,
    OPCODE_SUBI,
    OPCODE_SUBIS,
    OPCODE_SUBS,
    OPCODE_MUL,
    OPCODE_PRNT,
    OPCODE_PRNL,
    OPCODE_DUMP,
    OPCODE_HALT
} Opcode;

typedef struct {
    Format format;
    Opcode opcode;
    uint8_t condition;
    uint8_t rd;
    uint8_t rn;
    uint8_t rm;
    uint8_t rt;
    uint16_t shamt;
    int64_t immediate;
} DecodedInstruction;

static int64_t sign_extend(uint32_t value, unsigned int bits)
{
    uint32_t sign = UINT32_C(1) << (bits - 1);
    return (int64_t)(value ^ sign) - (int64_t)sign;
}

static int64_t decode_branch(uint32_t instruction)
{
    uint32_t op6 = instruction >> 26;
    uint32_t op8 = instruction >> 24;

    if (op6 == 0x05 || op6 == 0x25)
        return sign_extend(instruction & UINT32_C(0x03FFFFFF), 26) * 4;

    if ((op8 == 0x54 && (instruction & 0x10) == 0) ||
        op8 == 0xB4 || op8 == 0xB5)
        return sign_extend((instruction >> 5) & UINT32_C(0x7FFFF), 19) * 4;

    return INT64_MIN;
}

static DecodedInstruction decode(uint32_t instruction)
{
    DecodedInstruction result;
    memset(&result, 0, sizeof(result));

    if ((instruction >> 21 & 0x7FF) == 0x458) {
        result.format = FORMAT_R; result.opcode = OPCODE_ADD;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 22 & 0x3FF) == 0x244) {
        result.format = FORMAT_I; result.opcode = OPCODE_ADDI;
        result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x450) {
        result.format = FORMAT_R; result.opcode = OPCODE_AND;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 22 & 0x3FF) == 0x248) {
        result.format = FORMAT_I; result.opcode = OPCODE_ANDI;
        result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 26) == 0x05) {
        result.format = FORMAT_B; result.opcode = OPCODE_B;
        result.immediate = sign_extend(instruction & UINT32_C(0x03FFFFFF), 26) << 2;
    } else if ((instruction >> 24) == 0x54) {
        result.format = FORMAT_CB; result.opcode = OPCODE_BCOND;
        result.immediate = sign_extend((instruction >> 5) & UINT32_C(0x7FFFF), 19) << 2;
        result.rt = instruction & 0x1F;
        result.condition = instruction & 0xF;
    } else if ((instruction >> 26) == 0x25) {
        result.format = FORMAT_B; result.opcode = OPCODE_BL;
        result.immediate = sign_extend(instruction & UINT32_C(0x03FFFFFF), 26) << 2;
    } else if ((instruction >> 21 & 0x7FF) == 0x6B0) {
        result.format = FORMAT_R; result.opcode = OPCODE_BR;
        result.rn = (instruction >> 5) & 0x1F;
    } else if ((instruction >> 24) == 0xB5) {
        result.format = FORMAT_CB; result.opcode = OPCODE_CBNZ;
        result.immediate = sign_extend((instruction >> 5) & UINT32_C(0x7FFFF), 19) << 2;
        result.rt = instruction & 0x1F;
    } else if ((instruction >> 24) == 0xB4) {
        result.format = FORMAT_CB; result.opcode = OPCODE_CBZ;
        result.immediate = sign_extend((instruction >> 5) & UINT32_C(0x7FFFF), 19) << 2;
        result.rt = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x650) {
        result.format = FORMAT_R; result.opcode = OPCODE_EOR;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 22 & 0x3FF) == 0x348) {
        result.format = FORMAT_I; result.opcode = OPCODE_EORI;
        result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x7C2) {
        result.format = FORMAT_D; result.opcode = OPCODE_LDUR;
        result.immediate = sign_extend((instruction >> 12) & 0x1FF, 9);
        result.rn = (instruction >> 5) & 0x1F;
        result.rt = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x69B) {
        result.format = FORMAT_R; result.opcode = OPCODE_LSL;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x69A) {
        result.format = FORMAT_R; result.opcode = OPCODE_LSR;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x550) {
        result.format = FORMAT_R; result.opcode = OPCODE_ORR;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 22 & 0x3FF) == 0x2C8) {
        result.format = FORMAT_I; result.opcode = OPCODE_ORRI;
        result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x7C0) {
        result.format = FORMAT_D; result.opcode = OPCODE_STUR;
        result.immediate = sign_extend((instruction >> 12) & 0x1FF, 9);
        result.rn = (instruction >> 5) & 0x1F;
        result.rt = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x658) {
        result.format = FORMAT_R; result.opcode = OPCODE_SUB;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 22 & 0x3FF) == 0x344) {
        result.format = FORMAT_I; result.opcode = OPCODE_SUBI;
        result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x758) {
        result.format = FORMAT_R; result.opcode = OPCODE_SUBS;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 22 & 0x3FF) == 0x3C4) {
        result.format = FORMAT_I; result.opcode = OPCODE_SUBIS;
        result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x4D8) {
        result.format = FORMAT_R; result.opcode = OPCODE_MUL;
        result.rm = (instruction >> 16) & 0x1F;
        result.shamt = (instruction >> 10) & 0x3F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x7FD) {
        result.format = FORMAT_R; result.opcode = OPCODE_PRNT;
        result.rd = instruction & 0x1F;
    } else if ((instruction >> 21 & 0x7FF) == 0x7FC) {
        result.format = FORMAT_R; result.opcode = OPCODE_PRNL;
    } else if ((instruction >> 21 & 0x7FF) == 0x7FE) {
        result.format = FORMAT_R; result.opcode = OPCODE_DUMP;
    } else if ((instruction >> 21 & 0x7FF) == 0x7FF) {
        result.format = FORMAT_R; result.opcode = OPCODE_HALT;
    }

    return result;
}

static void reg_name(uint8_t reg, char *buffer, size_t size)
{
    if (reg == 28) snprintf(buffer, size, "SP");
    else if (reg == 29) snprintf(buffer, size, "FP");
    else if (reg == 30) snprintf(buffer, size, "LR");
    else if (reg == 31) snprintf(buffer, size, "XZR");
    else snprintf(buffer, size, "X%u", reg);
}

static const char *cond_name(uint8_t cond)
{
    static const char *names[] = {
        "EQ", "NE", "HS", "LO", "MI", "PL", "VS", "VC",
        "HI", "LS", "GE", "LT", "GT", "LE"
    };
    return cond < 14 ? names[cond] : "??";
}

static void print_instruction(const DecodedInstruction *dec, size_t pc_index)
{
    char rd[8], rn[8], rm[8], rt[8];
    reg_name(dec->rd, rd, sizeof(rd));
    reg_name(dec->rn, rn, sizeof(rn));
    reg_name(dec->rm, rm, sizeof(rm));
    reg_name(dec->rt, rt, sizeof(rt));

    int64_t target = (int64_t)pc_index + dec->immediate / 4;

    switch (dec->opcode) {
        case OPCODE_ADD:  printf("ADD %s, %s, %s\n", rd, rn, rm); break;
        case OPCODE_AND:  printf("AND %s, %s, %s\n", rd, rn, rm); break;
        case OPCODE_EOR:  printf("EOR %s, %s, %s\n", rd, rn, rm); break;
        case OPCODE_ORR:  printf("ORR %s, %s, %s\n", rd, rn, rm); break;
        case OPCODE_SUB:  printf("SUB %s, %s, %s\n", rd, rn, rm); break;
        case OPCODE_SUBS: printf("SUBS %s, %s, %s\n", rd, rn, rm); break;
        case OPCODE_MUL:  printf("MUL %s, %s, %s\n", rd, rn, rm); break;
        case OPCODE_LSL:  printf("LSL %s, %s, #%u\n", rd, rn, dec->shamt); break;
        case OPCODE_LSR:  printf("LSR %s, %s, #%u\n", rd, rn, dec->shamt); break;
        case OPCODE_BR:   printf("BR %s\n", rn); break;
        case OPCODE_PRNT: printf("PRNT %s\n", rd); break;
        case OPCODE_PRNL: puts("PRNL"); break;
        case OPCODE_DUMP: puts("DUMP"); break;
        case OPCODE_HALT: puts("HALT"); break;
        case OPCODE_ADDI:  printf("ADDI %s, %s, #%lld\n", rd, rn, (long long)dec->immediate); break;
        case OPCODE_ANDI:  printf("ANDI %s, %s, #%lld\n", rd, rn, (long long)dec->immediate); break;
        case OPCODE_EORI:  printf("EORI %s, %s, #%lld\n", rd, rn, (long long)dec->immediate); break;
        case OPCODE_ORRI:  printf("ORRI %s, %s, #%lld\n", rd, rn, (long long)dec->immediate); break;
        case OPCODE_SUBI:  printf("SUBI %s, %s, #%lld\n", rd, rn, (long long)dec->immediate); break;
        case OPCODE_SUBIS: printf("SUBIS %s, %s, #%lld\n", rd, rn, (long long)dec->immediate); break;
        case OPCODE_LDUR: printf("LDUR %s, [%s, #%lld]\n", rt, rn, (long long)dec->immediate); break;
        case OPCODE_STUR: printf("STUR %s, [%s, #%lld]\n", rt, rn, (long long)dec->immediate); break;
        case OPCODE_B:    printf("B L%lld\n", (long long)target); break;
        case OPCODE_BL:   printf("BL L%lld\n", (long long)target); break;
        case OPCODE_CBZ:  printf("CBZ %s, L%lld\n", rt, (long long)target); break;
        case OPCODE_CBNZ: printf("CBNZ %s, L%lld\n", rt, (long long)target); break;
        case OPCODE_BCOND: printf("B.%s L%lld\n", cond_name(dec->condition), (long long)target); break;
        default: fprintf(stderr, "Unknown instruction at index %zu\n", pc_index); break;
    }
}

#endif
