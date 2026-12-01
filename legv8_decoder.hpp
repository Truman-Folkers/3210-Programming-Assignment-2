#pragma once

#include <cstdint>
#include <limits>

namespace LEGv8 {

	enum class Format : uint8_t {

		UNKNOWN,
		R,
		I,
		D,
		B,
		CB,
		IM,
		IW

	};

	enum class Opcode : uint8_t {

		UNKNOWN,
		ADD,
		ADDI,
		AND,
		ANDI,
		B,
		Bcond,
		BL,
		BR,
		CBNZ,
		CBZ,
		EOR,
		EORI,
		LDUR,
		LSL,
		LSR,
		ORR,
		ORRI,
		STUR,
		SUB,
		SUBI,
		SUBIS,
		SUBS,
		MUL,
		PRNT,
		PRNL,
		DUMP,
		HALT

	};

	enum class Condition : uint8_t {
		EQ,
		NE,
		HS,
		LO,
		MI,
		PL,
		VS,
		VC,
		HI,
		LS,
		GE,
		LT,
		GT,
		LE,
	};

	struct DecodedInstruction {

		Format format = Format::UNKNOWN;
		Opcode opcode = Opcode::UNKNOWN;

		//uint8_t opcode = 0;

		uint8_t condition = 0;
		uint8_t rd = 0;
		uint8_t rn = 0;
		uint8_t rm = 0;
		uint8_t rt = 0;

		uint16_t shamt = 0;

		int64_t immediate = 0;

	};

	constexpr int64_t sign_extend(uint32_t value, unsigned bits) noexcept {
		const uint32_t sign = uint32_t(1) << (bits - 1);
		return static_cast<int64_t>(value ^ sign) - static_cast<int64_t>(sign);
	}

	constexpr int64_t decode_branch(uint32_t instruction) noexcept {
		const uint32_t op6 = instruction >> 26;
		const uint32_t op8 = instruction >> 24;

		// B (000101) and BL (100101) - 26-bit immediate
		if (op6 == 0b000101 || op6 == 0b100101)
			return sign_extend(instruction & 0x03FFFFFF, 26) * 4;

		// B.cond (01010100, bit 4 == 0), CBZ (10110100), CBNZ (10110101) - 19-bit immediate
		if ((op8 == 0b01010100 && (instruction & 0x10) == 0) || op8 == 0b10110100 || op8 == 0b10110101)
			return sign_extend((instruction >> 5) & 0x7FFFF, 19) * 4;

		return std::numeric_limits<int64_t>::min();
	}

	constexpr DecodedInstruction decode(uint32_t instruction) noexcept {
		DecodedInstruction result{};

		if ((instruction >> 21 & 0x7FF) == 0x458) {
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::ADD;
			return result;
		}

		if ((instruction >> 22 & 0x3FF) == 0x244) {
			result.format = Format::I;
			result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::ADDI;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x450){
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::AND;
			return result;
		}

		if((instruction >> 22 & 0x3FF) == 0x248){
			result.format = Format::I;
			result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::ANDI;
			return result;
		}

		if ((instruction >> 26) == 0b000101) {
			result.format = Format::B;
			result.immediate = sign_extend(instruction & 0x03FFFFFF, 26) << 2;
			result.opcode = Opcode::B;
			return result;
		}

		if ((instruction >> 24) == 0b01010100) {
			result.format = Format::CB;
			result.immediate = sign_extend((instruction >> 5) & 0x7FFFF, 19) << 2;
			result.rt = instruction & 0x1F;
			result.condition = instruction & 0xF;
			result.opcode = Opcode::Bcond;
			return result;
		}

		if((instruction >> 26) == 0b100101) {
			result.format = Format::B;
			result.immediate = sign_extend(instruction & 0x03FFFFFF, 26) << 2;
			result.opcode = Opcode::BL;
			return result;
		}

		if ((instruction >> 21 & 0x7FF) == 0x6B0) {
			result.format = Format::B;
			result.immediate = sign_extend((instruction >> 5) & 0x7FFFF, 19) << 2;
			result.rn = instruction & 0x1F;
			result.opcode = Opcode::BR;
			return result;
		}

		if((instruction >> 24) == 0b10110101) {
			result.format = Format::CB;
			result.immediate = sign_extend((instruction >> 5) & 0x7FFFF, 19) << 2;
			result.rt = instruction & 0x1F;
			result.opcode = Opcode::CBNZ;
			return result;
		}

		if((instruction >> 24) == 0b10110100) {
			result.format = Format::CB;
			result.immediate = sign_extend((instruction >> 5) & 0x7FFFF, 19) << 2;
			result.rt = instruction & 0x1F;
			result.opcode = Opcode::CBZ;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x650) {
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::EOR;
			return result;
		}

		if((instruction >> 22 & 0x3FF) == 0x348) {
			result.format = Format::I;
			result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::EORI;
			return result;
		}

		if ((instruction >> 21 & 0x7FF) == 0x7C2) {
			result.format = Format::D;
			result.immediate = sign_extend((instruction >> 12) & 0x1FF, 9);
			result.rn = (instruction >> 5) & 0x1F;
			result.rt = instruction & 0x1F;
			result.opcode = Opcode::LDUR;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x69B) {
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::LSL;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x69A) {
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::LSR;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x550) {
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::ORR;
			return result;
		}

		if((instruction >> 22 & 0x3FF) == 0x2C8) {
			result.format = Format::I;
			result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::ORRI;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x7C0) {
			result.format = Format::D;
			result.immediate = sign_extend((instruction >> 12) & 0x1FF, 9);
			result.rn = (instruction >> 5) & 0x1F;
			result.rt = instruction & 0x1F;
			result.opcode = Opcode::STUR;
			return result;
		}

		// sub, subi, subs, subis, mul, prnt, prnl, dump, halt
		if((instruction >> 21 & 0x7FF) == 0x658) {
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::SUB;
			return result;
		}

		if((instruction >> 22 & 0x3FF) == 0x344) {
			result.format = Format::I;
			result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::SUBI;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x758){
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::SUBS;
			return result;
		}

		if((instruction >> 22 & 0x3FF) == 0x3C4) {
			result.format = Format::I;
			result.immediate = sign_extend((instruction >> 10) & 0xFFF, 12);
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::SUBIS;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x4D8) { 
			result.format = Format::R;
			result.rm = (instruction >> 16) & 0x1F;
			result.shamt = (instruction >> 10) & 0x3F;
			result.rn = (instruction >> 5) & 0x1F;
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::MUL;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x7FD) { // i think these are psuedo instructions, check the vars
			result.format = Format::R;
			result.immediate = sign_extend((instruction >> 5) & 0x1F, 5);
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::PRNT;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x7FC) { // same
			result.format = Format::R;
			result.immediate = sign_extend((instruction >> 5) & 0x1F, 5);
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::PRNL;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x7FE) { // same
			result.format = Format::R;
			result.immediate = sign_extend((instruction >> 5) & 0x1F, 5);
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::DUMP;
			return result;
		}

		if((instruction >> 21 & 0x7FF) == 0x7FF) { // same
			result.format = Format::R;
			result.immediate = sign_extend((instruction >> 5) & 0x1F, 5);
			result.rd = instruction & 0x1F;
			result.opcode = Opcode::HALT;


		return result;
	}

}

// we need to : 
/* 
- add an opcode enum - done
- decode the remaining 22 instructions - done but needs checking
- write the instruction printer, map registers to x10, etc, branches to labels, etc
- use argv[1] instead of program.bin - done
- convert from big-endian after reading - done but needs checking on the remote server
*/