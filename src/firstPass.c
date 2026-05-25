/* firstPass.c: Implements the first pass of a two-pass assembler for an assembly language.
 * Processes assembly code to build symbol table, encode instructions, and handle data directives.
 * Generates code and data images, tracking instruction (IC) and data (DC) counters.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "firstPass.h"
#include "symbols.h"

/* Instruction Counter: Tracks current memory address for instructions, starting at 100 */
int IC = 100;
/* Data Counter: Tracks current memory address for data */
int DC = 0;
/* Final Instruction Counter: Stores final IC value after first pass */
int ICF = 0;
/* Final Data Counter: Stores final DC value after first pass */
int DCF = 0;
/* Code Image: Linked list storing encoded instruction words */
Word *code_image = NULL;
/* Data Image: Linked list storing encoded data words */
Word *data_image = NULL;

/* Converts a number to 10-bit two's complement representation for .data and .mat directives.
 * Handles both positive and negative values by masking or computing complement.
 * Parameters:
 *   value - The integer value to convert (long).
 * Returns:
 *   The 10-bit two's complement as an unsigned short.
 */
unsigned short convertToTwosComplement(long value) {
	/* Handle positive values: mask to 10 bits */
	if (value >= 0) {
		return (unsigned short)(value & 0x3FF);
	} else {
		/* Handle negative values: compute two's complement for 10 bits */
		unsigned short abs_value = (unsigned short)(-value & 0x3FF);
		return (~abs_value + 1) & 0x3FF;
	}
}

/* Converts a number to 8-bit two's complement and shifts left by 2 bits for immediate addressing.
 * Used for immediate operands in instructions, appending ARE bits (00).
 * Parameters:
 *   value - The integer value to convert (long).
 * Returns:
 *   The 8-bit two's complement shifted left by 2 as an unsigned short.
 */
unsigned short convertToTwosComplement8Bit(long value) {
	/* Handle positive values: mask to 8 bits, shift for ARE=00 */
	if (value >= 0) {
		return (unsigned short)((value & 0xFF) << 2);
	} else {
		/* Handle negative values: compute two's complement for 8 bits, shift for ARE=00 */
		unsigned short abs_value = (unsigned short)(-value & 0xFF);
		unsigned short twos_complement = (~abs_value + 1) & 0xFF;
		return (twos_complement << 2);
	}
}

/* Adds a new word (unsigned short value) to the end of the specified image linked list.
 * Allocates memory for a new node and appends it to the list.
 * Parameters:
 *   image - Pointer to the head of the linked list (Word **).
 *   value - The value to add (unsigned short).
 * Returns:
 *   None (void). Exits program on memory allocation failure.
 */
void addWord(Word **image, unsigned short value) {
	Word *new_node = (Word *)malloc(sizeof(Word));
	if (!new_node) {
		printf("Error: Memory allocation failed for image word.\n");
		exit(1);
	}
	new_node->value = value;
	new_node->next = NULL;
	/* If the list is empty, set the head to the new node */
	if (*image == NULL) {
		*image = new_node;
	} else {
		/* Traverse to the end of the list and append the new node */
		Word *current = *image;
		while (current->next) {
			current = current->next;
		}
		current->next = new_node;
	}
}

/* Frees all memory allocated for the specified image linked list.
 * Traverses the list, freeing each node.
 * Parameters:
 *   image - Pointer to the head of the linked list (Word **).
 * Returns:
 *   None (void). Sets the head pointer to NULL after freeing.
 */
void freeImage(Word **image) {
	Word *current = *image;
	Word *next;
	/* Traverse and free each node */
	while (current) {
		next = current->next;
		free(current);
		current = next;
	}
	*image = NULL;
}

/* Extracts an operand from the source string and trims leading/trailing whitespace.
 * Copies non-whitespace, non-comma characters into the destination buffer.
 * Parameters:
 *   dest - Destination buffer for the trimmed operand (char *).
 *   src - Source string containing the operand (const char *).
 *   max_length - Maximum length for the operand (int).
 * Returns:
 *   Pointer to the destination buffer (char *).
 */
char *extractAndTrimOperand(char *dest, const char *src, int max_length) {
	int i = 0, j = 0;
	/* Skip leading whitespace */
	while (isspace(src[i])) i++;
	/* Copy operand characters until whitespace, comma, or end */
	while (src[i] && !isspace(src[i]) && src[i] != ',' && src[i] != '\n' && src[i] != ';' && i < max_length - 1) {
		dest[j++] = src[i++];
	}
	/* Trim trailing whitespace */
	while (j > 0 && isspace(dest[j-1])) j--;
	dest[j] = '\0';
	return dest;
}

/* Validates a symbol (label) name according to assembly rules.
 * Checks starting character, allowed characters, length, and conflicts with instructions.
 * Parameters:
 *   name - The symbol name to validate (const char *).
 *   instructions_table - Table of instruction info for conflict checks (const InstructionInfo *).
 * Returns:
 *   1 if valid, 0 otherwise (int).
 */
int isValidSymbolName(const char *name, const InstructionInfo *instructions_table) {
	int i;
	if (!name || !name[0] || (!isalpha(name[0]) && name[0] != '_')) return 0;
	/* Check each character is alphanumeric or underscore */
	for (i = 1; name[i]; i++) {
		if (!isalnum(name[i]) && name[i] != '_') return 0;
	}
	/* Check maximum length */
	if (strlen(name) > MAX_LABEL_LENGTH) return 0;
	/* Check for conflicts with instruction names */
	for (i = 0; i < INSTRUCTIONS_COUNT; i++) {
		if (strcmp(name, instructions_table[i].name) == 0) return 0;
	}
	return 1;
}

/* Retrieves the opcode for a given instruction name and sets the instructions table pointer.
 * Searches a static table of instructions; reports error on unknown instruction.
 * Parameters:
 *   instruction_name - Name of the instruction (const char *).
 *   line_number - Current line number for error reporting (int).
 *   table - Pointer to receive the instructions table (const InstructionInfo **).
 * Returns:
 *   Opcode if found (int), -1 on error.
 */
int getOpcode(const char *instruction_name, int line_number, const InstructionInfo **table) {
	int i;
	/* Static table of all supported instructions with opcodes, operand counts, and allowed addressing methods */
	static const InstructionInfo instructions_table[] = {
		{"mov", 0, 2, {0,1,2,3}, {1,2,3}},
		{"cmp", 1, 2, {0,1,2,3}, {0,1,2,3}},
		{"add", 2, 2, {0,1,2,3}, {1,2,3}},
		{"sub", 3, 2, {0,1,2,3}, {1,2,3}},
		{"not", 4, 1, {-1}, {1,2,3}},
		{"clr", 5, 1, {-1}, {1,2,3}},
		{"lea", 6, 2, {1,2}, {1,2,3}},
		{"inc", 7, 1, {-1}, {1,2,3}},
		{"dec", 8, 1, {-1}, {1,2,3}},
		{"jmp", 9, 1, {-1}, {1,2,3}},
		{"bne", 10, 1, {-1}, {1,2,3}},
		{"red", 11, 1, {-1}, {1,2,3}},
		{"prn", 12, 1, {-1}, {0,1,2,3}},
		{"jsr", 13, 1, {-1}, {1,2,3}},
		{"rts", 14, 0, {-1}, {-1}},
		{"stop", 15, 0, {-1}, {-1}}
	};
	*table = instructions_table;
	/* Search for matching instruction name */
	for (i = 0; i < INSTRUCTIONS_COUNT; i++) {
		if (strcmp(instruction_name, instructions_table[i].name) == 0) {
			return instructions_table[i].opcode;
		}
	}
	/* Report error if instruction is non-empty but not found */
	if (instruction_name[0] != '\0') {
		printf("Line %d: Error: Unknown instruction '%s'.\n", line_number, instruction_name);
	}
	return -1;
}

/* Checks if a specific addressing method is allowed for an instruction.
 * Scans the array of allowed methods.
 * Parameters:
 *   allowed_methods - Array of allowed addressing methods (const int[]).
 *   method - The addressing method to check (AddressingMethod).
 * Returns:
 *   1 if supported, 0 otherwise (int).
 */
int isAddressingMethodSupported(const int allowed_methods[], AddressingMethod method) {
	int i;
	/* Scan until -1 terminator or match found */
	for (i = 0; i < MAX_ADDRESSING_METHODS && allowed_methods[i] != -1; i++) {
		if (allowed_methods[i] == method) return 1;
	}
	return 0;
}

/* Determines the addressing method of an operand based on its syntax.
 * Supports immediate (#), register (r0-r7), matrix (label[rX][rY]), or direct (label).
 * Validates syntax and reports errors.
 * Parameters:
 *   operand - The operand string (const char *).
 *   line_number - Current line number for error reporting (int).
 * Returns:
 *   AddressingMethod enum value, or -1 on error.
 */
AddressingMethod getAddressingMethod(const char *operand, int line_number) {
	const InstructionInfo *instructions_table;
	/* Handle empty operand */
	if (!operand || operand[0] == '\0') {
		printf("Line %d: Error: Empty operand.\n", line_number);
		return -1;
	}
	/* Immediate addressing: # followed by integer */
	if (operand[0] == '#') {
		char *end;
		strtol(operand + 1, &end, 10);
		if (*end == '\0') {
			return IMMEDIATE_ADDRESSING;
		}
		printf("Line %d: Error: Invalid immediate operand '%s'.\n", line_number, operand);
		return -1;
	}
	/* Register addressing: r0 to r7 */
	if (operand[0] == 'r' && operand[1] >= '0' && operand[1] <= '7' && operand[2] == '\0') {
		return REGISTER_ADDRESSING;
	}
	/* Matrix addressing: label[rX][rY] with validation */
	if (strchr(operand, '[') && strchr(operand, ']')) {
		char label[MAX_LABEL_LENGTH + 1];
		char reg1[3], reg2[3];
		if (sscanf(operand, "%[^[][r%2[0-7]][r%2[0-7]]", label, reg1, reg2) == 3 && reg1[1] == '\0' && reg2[1] == '\0') {
			getOpcode("", line_number, &instructions_table);
			if (!isValidSymbolName(label, instructions_table)) {
				printf("Line %d: Error: Invalid label '%s' in matrix addressing.\n", line_number, label);
				return -1;
			}
			return MATRIX_ADDRESSING;
		}
		printf("Line %d: Error: Invalid matrix addressing syntax '%s'. Use format label[rX][rY] with r0-r7.\n", line_number, operand);
		return -1;
	}
	/* Direct addressing: valid symbol name */
	getOpcode("", line_number, &instructions_table);
	if (isValidSymbolName(operand, instructions_table)) {
		return DIRECT_ADDRESSING;
	}
	printf("Line %d: Error: Invalid operand '%s'.\n", line_number, operand);
	return -1;
}

/* Processes an assembly instruction line, encoding it into the code image.
 * Validates operands, addressing methods, and encodes words; adds backpatches for labels.
 * Parameters:
 *   line_ptr - Pointer to the operands part of the line (char *).
 *   instruction_name - Name of the instruction (const char *).
 *   line_number - Current line number for error reporting (int).
 * Returns:
 *   Size of the encoded instruction (int), or 0 on error.
 */
int handleInstruction(char *line_ptr, const char *instruction_name, int line_number) {
	int opcode;
	const InstructionInfo *instr_info;
	int operand_count;
	int instruction_size = 1; /* Starts with 1 for the first word */
	char *operands[MAX_OPERANDS] = {0};
	int current_operands_count = 0;
	AddressingMethod src_method = -1;
	AddressingMethod dest_method = -1;
	char *temp_ptr = line_ptr;
	char *end;
	char operand_buffer[MAX_LINE_LENGTH];
	char *next_comma;
	int i;
	unsigned short first_word;
	char label[MAX_LABEL_LENGTH + 1];
	char reg1[3], reg2[3];
	unsigned short encoded;
	long val;
	const InstructionInfo *instructions_table;

	/* Get opcode and instruction info */
	opcode = getOpcode(instruction_name, line_number, &instructions_table);
	if (opcode == -1) return 0;
	instr_info = &instructions_table[opcode];
	operand_count = instr_info->operand_count;

	/* Parse operands separated by commas */
	next_comma = strchr(temp_ptr, ',');
	while (temp_ptr && *temp_ptr != '\0' && *temp_ptr != '\n' && *temp_ptr != ';') {
		if (current_operands_count >= MAX_OPERANDS) {
			printf("Line %d: Error: Too many operands for '%s'. Expected %d.\n", line_number, instruction_name, operand_count);
			for (i = 0; i < current_operands_count; i++) {
				if (operands[i]) free(operands[i]);
			}
			return 0;
		}
		end = next_comma ? next_comma : temp_ptr + strlen(temp_ptr);
		strncpy(operand_buffer, temp_ptr, end - temp_ptr);
		operand_buffer[end - temp_ptr] = '\0';
		extractAndTrimOperand(operand_buffer, operand_buffer, MAX_LINE_LENGTH);
		if (operand_buffer[0] == '\0') {
			printf("Line %d: Error: Empty operand for '%s'.\n", line_number, instruction_name);
			for (i = 0; i < current_operands_count; i++) {
				if (operands[i]) free(operands[i]);
			}
			return 0;
		}
		operands[current_operands_count] = my_strdup(operand_buffer);
		if (!operands[current_operands_count]) {
			printf("Line %d: Error: Memory allocation failed for operand.\n", line_number);
			for (i = 0; i < current_operands_count; i++) {
				if (operands[i]) free(operands[i]);
			}
			return 0;
		}
		current_operands_count++;
		temp_ptr = next_comma ? next_comma + 1 : NULL;
		next_comma = temp_ptr ? strchr(temp_ptr, ',') : NULL;
	}

	/* Validate operand count */
	if (current_operands_count != operand_count) {
		printf("Line %d: Error: Incorrect number of operands for '%s'. Expected %d, got %d.\n", line_number, instruction_name, operand_count, current_operands_count);
		for (i = 0; i < current_operands_count; i++) {
			if (operands[i]) free(operands[i]);
		}
		return 0;
	}

	/* Determine and validate destination addressing method */
	if (operand_count >= 1) {
		dest_method = getAddressingMethod(operands[operand_count-1], line_number);
		if (dest_method == -1) {
			for (i = 0; i < current_operands_count; i++) {
				if (operands[i]) free(operands[i]);
			}
			return 0;
		}
		if (!isAddressingMethodSupported(instr_info->dest_addressing, dest_method)) {
			printf("Line %d: Error: Invalid addressing method for destination '%s' in '%s'.\n", line_number, operands[operand_count-1], instruction_name);
			for (i = 0; i < current_operands_count; i++) {
				if (operands[i]) free(operands[i]);
			}
			return 0;
		}
	}
	/* Determine and validate source addressing method (for 2-operand instructions) */
	if (operand_count == 2) {
		src_method = getAddressingMethod(operands[0], line_number);
		if (src_method == -1) {
			for (i = 0; i < current_operands_count; i++) {
				if (operands[i]) free(operands[i]);
			}
			return 0;
		}
		if (!isAddressingMethodSupported(instr_info->src_addressing, src_method)) {
			printf("Line %d: Error: Invalid addressing method for source '%s' in '%s'.\n", line_number, operands[0], instruction_name);
			for (i = 0; i < current_operands_count; i++) {
				if (operands[i]) free(operands[i]);
			}
			return 0;
		}
	}

	/* Encode the first word: opcode + addressing methods + ARE=00 */
	first_word = (opcode << 6) | ((src_method == -1 ? 0 : src_method) << 4) | ((dest_method == -1 ? 0 : dest_method) << 2) | 0;
	addWord(&code_image, first_word);

	/* Encode source operand if present */
	if (operand_count == 2) {
		if (src_method == IMMEDIATE_ADDRESSING) {
			val = strtol(operands[0]+1, &end, 10);
			if (end == operands[0]+1 || *end != '\0') {
				printf("Line %d: Error: Invalid immediate value '%s'.\n", line_number, operands[0]);
				for (i = 0; i < current_operands_count; i++) {
					if (operands[i]) free(operands[i]);
				}
				return 0;
			}
			if (val < -128 || val > 127) {
				printf("Line %d: Error: Immediate value %ld out of range (-128 to 127).\n", line_number, val);
				for (i = 0; i < current_operands_count; i++) {
					if (operands[i]) free(operands[i]);
				}
				return 0;
			}
			encoded = convertToTwosComplement8Bit(val);
			addWord(&code_image, encoded);
			instruction_size += 1;
		} else if (src_method == REGISTER_ADDRESSING) {
			int reg = operands[0][1] - '0';
			if (dest_method == REGISTER_ADDRESSING) {
				int dest_reg = operands[operand_count-1][1] - '0';
				addWord(&code_image, (reg << 6) | (dest_reg << 2));
				instruction_size += 1;
			} else {
				addWord(&code_image, (reg << 6));
				instruction_size += 1;
			}
		} else if (src_method == DIRECT_ADDRESSING) {
			addWord(&code_image, 0); /* Placeholder for label address */
			addBackpatch(IC + instruction_size, operands[0]);
			instruction_size += 1;
		} else if (src_method == MATRIX_ADDRESSING) {
			if (sscanf(operands[0], "%[^[][r%1[0-7]][r%1[0-7]]", label, reg1, reg2) != 3) {
				printf("Line %d: Error: Invalid matrix addressing '%s'.\n", line_number, operands[0]);
				for (i = 0; i < current_operands_count; i++) {
					if (operands[i]) free(operands[i]);
				}
				return 0;
			}
			addWord(&code_image, 0); /* Placeholder for label address */
			addBackpatch(IC + instruction_size, label);
			addWord(&code_image, ((reg1[0] - '0') << 6) | ((reg2[0] - '0') << 2));
			instruction_size += 2;
		}
	}
	/* Encode destination operand if present */
	if (operand_count >= 1) {
		if (dest_method == IMMEDIATE_ADDRESSING) {
			val = strtol(operands[operand_count-1]+1, &end, 10);
			if (end == operands[operand_count-1]+1 || *end != '\0') {
				printf("Line %d: Error: Invalid immediate value '%s'.\n", line_number, operands[operand_count-1]);
				for (i = 0; i < current_operands_count; i++) {
					if (operands[i]) free(operands[i]);
				}
				return 0;
			}
			if (val < -128 || val > 127) {
				printf("Line %d: Error: Immediate value %ld out of range (-128 to 127).\n", line_number, val);
				for (i = 0; i < current_operands_count; i++) {
					if (operands[i]) free(operands[i]);
				}
				return 0;
			}
			encoded = convertToTwosComplement8Bit(val);
			addWord(&code_image, encoded);
			instruction_size += 1;
		} else if (dest_method == REGISTER_ADDRESSING) {
			if (operand_count == 2 && src_method == REGISTER_ADDRESSING) {
				/* Already handled with source */
			} else {
				int reg = operands[operand_count-1][1] - '0';
				addWord(&code_image, (reg << 2));
				instruction_size += 1;
			}
		} else if (dest_method == DIRECT_ADDRESSING) {
			addWord(&code_image, 0); /* Placeholder for label address */
			addBackpatch(IC + instruction_size, operands[operand_count-1]);
			instruction_size += 1;
		} else if (dest_method == MATRIX_ADDRESSING) {
			if (sscanf(operands[operand_count-1], "%[^[][r%1[0-7]][r%1[0-7]]", label, reg1, reg2) != 3) {
				printf("Line %d: Error: Invalid matrix addressing '%s'.\n", line_number, operands[operand_count-1]);
				for (i = 0; i < current_operands_count; i++) {
					if (operands[i]) free(operands[i]);
				}
				return 0;
			}
			addWord(&code_image, 0); /* Placeholder for label address */
			addBackpatch(IC + instruction_size, label);
			addWord(&code_image, ((reg1[0] - '0') << 6) | ((reg2[0] - '0') << 2));
			instruction_size += 2;
		}
	}

	/* Free allocated operand strings */
	for (i = 0; i < current_operands_count; i++) {
		if (operands[i]) free(operands[i]);
	}
	/* Update IC with the instruction size */
	IC += instruction_size;
	return instruction_size;
}

/* Handles the .string directive, encoding each character and null terminator into the data image.
 * Validates quotes and string termination.
 * Parameters:
 *   line_ptr - Pointer to the string part of the line (char *).
 *   line_number - Current line number for error reporting (int).
 *   error_flag - Pointer to flag for error indication (int *).
 * Returns:
 *   None (void). Updates DC and data_image; sets error_flag on failure.
 */
void handleStringDirective(char *line_ptr, int line_number, int *error_flag) {
	char *start, *end;
	/* Skip leading whitespace */
	while (isspace(*line_ptr)) line_ptr++;
	if (*line_ptr != '"') {
		printf("Line %d: Error: Invalid string directive syntax. Missing opening quote.\n", line_number);
		*error_flag = 1;
		return;
	}
	start = line_ptr + 1;
	end = strchr(start, '"');
	if (!end) {
		printf("Line %d: Error: Unterminated string.\n", line_number);
		*error_flag = 1;
		return;
	}
	/* Encode each character as 8-bit value */
	while (start < end) {
		addWord(&data_image, (unsigned short)(*start & 0xFF));
		DC++;
		start++;
	}
	/* Add null terminator */
	addWord(&data_image, 0);
	DC++;
}

/* Handles the .data directive, parsing and encoding comma-separated numeric values into data image.
 * Validates each value's format and range (-512 to 511).
 * Parameters:
 *   line_ptr - Pointer to the data values part of the line (char *).
 *   line_number - Current line number for error reporting (int).
 *   error_flag - Pointer to flag for error indication (int *).
 * Returns:
 *   None (void). Updates DC and data_image; sets error_flag on failure.
 */
void handleDataDirective(char *line_ptr, int line_number, int *error_flag) {
	char *token;
	long val;
	char *end;
	char operand_buffer[MAX_LINE_LENGTH];

	/* Parse each value separated by commas */
	while (*line_ptr && *line_ptr != '\n' && *line_ptr != ';') {
		while (isspace(*line_ptr)) line_ptr++;
		if (*line_ptr == '\0' || *line_ptr == '\n' || *line_ptr == ';') break;
		token = line_ptr;
		while (*line_ptr && *line_ptr != ',' && *line_ptr != '\n' && *line_ptr != ';') line_ptr++;
		if (*line_ptr == ',') {
			*line_ptr = '\0';
			line_ptr++;
		}
		extractAndTrimOperand(operand_buffer, token, MAX_LINE_LENGTH);
		if (operand_buffer[0] == '\0') {
			printf("Line %d: Error: Empty data value.\n", line_number);
			*error_flag = 1;
			return;
		}
		val = strtol(operand_buffer, &end, 10);
		if (end == operand_buffer || *end != '\0') {
			printf("Line %d: Error: Invalid data value '%s'.\n", line_number, operand_buffer);
			*error_flag = 1;
			return;
		}
		if (val < -512 || val > 511) {
			printf("Line %d: Error: Data value %ld out of range (-512 to 511).\n", line_number, val);
			*error_flag = 1;
			return;
		}
		addWord(&data_image, convertToTwosComplement(val));
		DC++;
	}
}

/* Handles the .mat directive, parsing dimensions and values, encoding into data image.
 * Validates dimensions, value count, format, and range (-512 to 511); pads with zeros if needed.
 * Parameters:
 *   line_ptr - Pointer to the matrix part of the line (char *).
 *   line_number - Current line number for error reporting (int).
 *   error_flag - Pointer to flag for error indication (int *).
 * Returns:
 *   None (void). Updates DC and data_image; sets error_flag on failure.
 */
void handleMatrixDirective(char *line_ptr, int line_number, int *error_flag) {
	int rows, cols;
	char *token;
	long val;
	char *end;
	char operand_buffer[MAX_LINE_LENGTH];
	int value_count = 0;
	int expected_values;

	/* Skip whitespace and parse dimensions [rows][cols] */
	while (isspace(*line_ptr)) line_ptr++;
	if (sscanf(line_ptr, "[%d][%d]", &rows, &cols) != 2) {
		printf("Line %d: Error: Invalid matrix dimensions. Must be positive integers.\n", line_number);
		*error_flag = 1;
		return;
	}
	if (rows <= 0 || cols <= 0) {
		printf("Line %d: Error: Matrix dimensions must be positive integers.\n", line_number);
		*error_flag = 1;
		return;
	}
	expected_values = rows * cols;
	/* Skip over dimensions in the line */
	while (*line_ptr && *line_ptr != ']') line_ptr++;
	if (*line_ptr) line_ptr++;
	while (*line_ptr && *line_ptr != ']') line_ptr++;
	if (*line_ptr) line_ptr++;
	while (isspace(*line_ptr)) line_ptr++;

	/* Parse and encode values */
	while (*line_ptr && *line_ptr != '\n' && *line_ptr != ';') {
		if (value_count >= expected_values) {
			printf("Line %d: Error: Too many values for matrix [%d][%d]. Expected %d.\n", 
			       line_number, rows, cols, expected_values);
			*error_flag = 1;
			return;
		}
		token = line_ptr;
		while (*line_ptr && *line_ptr != ',' && *line_ptr != '\n' && *line_ptr != ';') line_ptr++;
		if (*line_ptr == ',') {
			*line_ptr = '\0';
			line_ptr++;
		}
		extractAndTrimOperand(operand_buffer, token, MAX_LINE_LENGTH);
		if (operand_buffer[0] == '\0') {
			printf("Line %d: Error: Empty matrix value.\n", line_number);
			*error_flag = 1;
			return;
		}
		val = strtol(operand_buffer, &end, 10);
		if (end == operand_buffer || *end != '\0') {
			printf("Line %d: Error: Invalid matrix value '%s'.\n", line_number, operand_buffer);
			*error_flag = 1;
			return;
		}
		if (val < -512 || val > 511) {
			printf("Line %d: Error: Matrix value %ld out of range (-512 to 511).\n", line_number, val);
			*error_flag = 1;
			return;
		}
		addWord(&data_image, convertToTwosComplement(val));
		DC++;
		value_count++;
	}

	/* Pad with zeros if fewer values provided */
	while (value_count < expected_values) {
		addWord(&data_image, convertToTwosComplement(0));
		DC++;
		value_count++;
	}
}

/* Performs the first pass of the assembler on the input file.
 * Reads lines, processes labels, directives, and instructions; builds symbol table and images.
 * Handles errors and cleans up on failure.
 * Parameters:
 *   filename - Name of the input .am file (const char *).
 * Returns:
 *   1 on success, 0 on failure (int).
 */
int firstPass(const char *filename) {
	FILE *file;
	char line[MAX_LINE_LENGTH];
	char *line_ptr;
	char instruction_name[MAX_INSTRUCTION_LENGTH + 1];
	char label[MAX_LABEL_LENGTH + 1];
	char *end;
	int line_number = 0;
	int has_label;
	int errors = 0;
	int error_flag;
	const InstructionInfo *instructions_table;

	/* Open the file for reading */
	file = fopen(filename, "r");
	if (!file) {
		printf("Error: Cannot open file %s for reading.\n", filename);
		errors++;
		return 0;
	}

	/* Process each line */
	while (fgets(line, MAX_LINE_LENGTH, file)) {
		line_number++;
		error_flag = 0;
		line_ptr = line;
		while (isspace(*line_ptr)) line_ptr++;
		/* Skip empty or comment lines */
		if (*line_ptr == '\0' || *line_ptr == '\n' || *line_ptr == ';') {
			continue;
		}

		has_label = 0;
		label[0] = '\0';
		getOpcode("", line_number, &instructions_table);
		/* Check for label: starts with alpha/underscore, ends with : */
		if (isalpha(*line_ptr) || *line_ptr == '_') {
			end = line_ptr;
			while (*end && (isalnum(*end) || *end == '_')) end++;
			if (*end == ':') {
				if (end - line_ptr > MAX_LABEL_LENGTH) {
					printf("Line %d: Error: Label '%.*s' too long.\n", line_number, (int)(end - line_ptr), line_ptr);
					errors++;
					continue;
				}
				strncpy(label, line_ptr, end - line_ptr);
				label[end - line_ptr] = '\0';
				if (!isValidSymbolName(label, instructions_table)) {
					printf("Line %d: Error: Invalid label name '%s'. Must start with a letter or underscore and contain only alphanumeric characters or underscores.\n", line_number, label);
					errors++;
					continue;
				}
				has_label = 1;
				line_ptr = end + 1;
				while (isspace(*line_ptr)) line_ptr++;
			}
		} else if (isdigit(*line_ptr)) {
			end = line_ptr;
			while (*end && (isalnum(*end) || *end == '_')) end++;
			if (*end == ':') {
				printf("Line %d: Error: Invalid label name '%.*s'. Labels must start with a letter or underscore.\n", line_number, (int)(end - line_ptr), line_ptr);
				errors++;
				continue;
			}
		}

		/* Check for missing instruction after label */
		if (*line_ptr == '\0' || *line_ptr == '\n' || *line_ptr == ';') {
			if (has_label) {
				printf("Line %d: Error: Missing instruction or directive after label '%s'.\n", line_number, label);
				errors++;
			}
			continue;
		}

		/* Extract instruction or directive name */
		instruction_name[0] = '\0';
		end = line_ptr;
		while (*end && !isspace(*end) && *end != '\n' && *end != ';') end++;
		if (end - line_ptr >= MAX_INSTRUCTION_LENGTH) {
			printf("Line %d: Error: Instruction or directive name too long.\n", line_number);
			errors++;
			continue;
		}
		strncpy(instruction_name, line_ptr, end - line_ptr);
		instruction_name[end - line_ptr] = '\0';
		line_ptr = end;
		while (isspace(*line_ptr)) line_ptr++;

		/* Handle directives starting with . */
		if (instruction_name[0] == '.') {
			if (strcmp(instruction_name, ".data") == 0) {
				if (has_label) {
					if (!addSymbol(label, DC, DATA)) {
						printf("Line %d: Error: Failed to add symbol '%s'.\n", line_number, label);
						errors++;
					}
				}
				handleDataDirective(line_ptr, line_number, &error_flag);
				if (error_flag) errors++;
				continue;
			} else if (strcmp(instruction_name, ".string") == 0) {
				if (has_label) {
					if (!addSymbol(label, DC, DATA)) {
						printf("Line %d: Error: Failed to add symbol '%s'.\n", line_number, label);
						errors++;
					}
				}
				handleStringDirective(line_ptr, line_number, &error_flag);
				if (error_flag) errors++;
				continue;
			} else if (strcmp(instruction_name, ".mat") == 0) {
				if (has_label) {
					if (!addSymbol(label, DC, DATA)) {
						printf("Line %d: Error: Failed to add symbol '%s'.\n", line_number, label);
						errors++;
					}
				}
				handleMatrixDirective(line_ptr, line_number, &error_flag);
				if (error_flag) errors++;
				continue;
			} else if (strcmp(instruction_name, ".extern") == 0) {
				char operand_buffer[MAX_LINE_LENGTH];
				extractAndTrimOperand(operand_buffer, line_ptr, MAX_LINE_LENGTH);
				if (operand_buffer[0] == '\0') {
					printf("Line %d: Error: Missing operand for .extern directive.\n", line_number);
					errors++;
					continue;
				}
				if (!isValidSymbolName(operand_buffer, instructions_table)) {
					printf("Line %d: Error: Invalid symbol name '%s' for .extern directive.\n", line_number, operand_buffer);
					errors++;
					continue;
				}
				if (!addSymbol(operand_buffer, 0, EXTERNAL)) {
					printf("Line %d: Error: Failed to add external symbol '%s'.\n", line_number, operand_buffer);
					errors++;
				}
				continue;
			} else if (strcmp(instruction_name, ".entry") == 0) {
				char operand_buffer[MAX_LINE_LENGTH];
				extractAndTrimOperand(operand_buffer, line_ptr, MAX_LINE_LENGTH);
				if (operand_buffer[0] == '\0') {
					printf("Line %d: Error: Missing operand for .entry directive.\n", line_number);
					errors++;
				}
				continue;
			} else {
				printf("Line %d: Error: Unknown directive '%s'.\n", line_number, instruction_name);
				errors++;
				continue;
			}
		}

		/* Add label for code if present */
		if (has_label) {
			if (!addSymbol(label, IC, CODE)) {
				printf("Line %d: Error: Failed to add symbol '%s'.\n", line_number, label);
				errors++;
			}
		}
		/* Handle instruction encoding */
		if (!handleInstruction(line_ptr, instruction_name, line_number)) {
			errors++;
		}
	}

	/* Store final counters */
	ICF = IC;
	DCF = DC;
	if (file) {
		fclose(file);
	}
	/* Report errors and clean up if any */
	if (errors > 0) {
		printf("Error: %d error(s) found in first pass for %s.\n", errors, filename);
		freeImage(&code_image);
		freeImage(&data_image);
		freeBackpatches();
		freeSymbols();
		freeExternalRefs();
		return 0;
	} else {
		return 1;
	}
}

/* Resets all global assembler state variables and frees associated memory.
 * Prepares for processing a new file by clearing counters and images.
 * Parameters:
 *   None.
 * Returns:
 *   None (void).
 */
void resetAssemblerState(void) {
	IC = 100;
	DC = 0;
	ICF = 0;
	DCF = 0;
	if (code_image) freeImage(&code_image);
	if (data_image) freeImage(&data_image);
	freeBackpatches();
	freeSymbols();
	freeExternalRefs();
}
