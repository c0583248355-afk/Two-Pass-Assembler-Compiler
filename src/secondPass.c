/* secondPass.c: Implements the second pass of a two-pass assembler.
 * Resolves symbol addresses, processes .entry directives, updates code image,
 * and generates output files (.ob, .ent, .ext).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "symbols.h"
#include "firstPass.h"
#include "secondPass.h"

/* External variables from firstPass.c */
/* Code image linked list containing encoded instruction words */
extern Word *code_image;
/* Data image linked list containing encoded data words */
extern Word *data_image;
/* Final Instruction Counter: Final IC value after first pass */
extern int ICF;
/* Final Data Counter: Final DC value after first pass */
extern int DCF;
/* List of unresolved symbol references for backpatching */
extern Backpatch *backpatch_list;

/* Converts a 10-bit value to a 5-character base-4 representation (digits: a=0, b=1, c=2, d=3).
 * Used for output file formatting.
 * Parameters:
 *   value - The 10-bit value to convert (unsigned short).
 *   buffer - Destination buffer for the base-4 string, must be at least 6 chars (char *).
 * Returns:
 *   None (void). Writes result to buffer or does nothing if buffer is NULL.
 */
void convertToBase4(unsigned short value, char *buffer) {
	int i;
	/* Validate buffer */
	if (!buffer) return;
	value &= 0x3FF; /* Mask to 10 bits */
	/* Convert each 2-bit segment to a base-4 digit */
	for (i = 4; i >= 0; i--) {
		int digit = (value >> (i * 2)) & 0x3;
		buffer[4 - i] = 'a' + digit;
	}
	buffer[5] = '\0';
}

/* Converts a 10-bit value to a 10-character binary representation (0 or 1).
 * Used for debugging output.
 * Parameters:
 *   value - The 10-bit value to convert (unsigned short).
 *   buffer - Destination buffer for the binary string, must be at least 11 chars (char *).
 * Returns:
 *   None (void). Writes result to buffer or does nothing if buffer is NULL.
 */
void convertToBinary(unsigned short value, char *buffer) {
	int i;
	/* Validate buffer */
	if (!buffer) return;
	value &= 0x3FF; /* Mask to 10 bits */
	/* Convert each bit to '0' or '1' */
	for (i = 9; i >= 0; i--) {
		buffer[9 - i] = (value & (1 << i)) ? '1' : '0';
	}
	buffer[10] = '\0';
}

/* Prints code and data images for debugging purposes.
 * Outputs each word in base-4 and binary formats with corresponding addresses.
 * Parameters:
 *   None.
 * Returns:
 *   None (void).
 */
void printCodeImage(void) {
	Word *current;        /* Current word in image */
	int address = 100;    /* Starting address for code */
	char base4[6];        /* Buffer for base-4 representation */
	char binary[11];      /* Buffer for binary representation */

	/* Process code image */
	current = code_image;
	if (!current) {
		/* No code image to print */
	}
	while (current) {
		convertToBase4(current->value, base4);
		convertToBinary(current->value, binary);
		current = current->next;
		address++;
	}

	/* Process data image, starting at ICF */
	current = data_image;
	address = ICF;
	if (!current) {
		/* No data image to print */
	}
	while (current) {
		convertToBase4(current->value, base4);
		convertToBinary(current->value, binary);
		current = current->next;
		address++;
	}
}

/* Writes output files (.ob, .ent, .ext) based on assembled code and data.
 * Generates object file (.ob) with code and data images, entry file (.ent) for entry symbols,
 * and external file (.ext) for external references.
 * Parameters:
 *   filename - Name of the input .am file (const char *).
 *   has_errors - Flag indicating if errors occurred in second pass (int).
 * Returns:
 *   None (void). Creates files or reports errors.
 */
void writeOutputFiles(const char *filename, int has_errors) {
	FILE *ob_file = NULL;      /* File pointer for .ob file */
	FILE *ent_file = NULL;     /* File pointer for .ent file */
	FILE *ext_file = NULL;     /* File pointer for .ext file */
	Word *current;             /* Current word in image */
	Symbol *symbol;            /* Current symbol */
	ExternalRef *ext_ref;      /* Current external reference */
	char base4[6];             /* Buffer for base-4 value */
	char address_base4[6];     /* Buffer for address in base-4 */
	char icf_base4[6];         /* Buffer for ICF in base-4 */
	char dcf_base4[6];         /* Buffer for DCF in base-4 */
	char ob_filename[256];     /* .ob filename */
	char ent_filename[256];    /* .ent filename */
	char ext_filename[256];    /* .ext filename */
	int address = 100;         /* Current address for output */
	int has_entries = 0;       /* Flag for .ent file creation */
	int has_externals = 0;     /* Flag for .ext file creation */
	char *base_filename;       /* Filename without .am extension */
	unsigned short adjusted_address; /* Adjusted address for DATA symbols */

	/* Validate filename */
	if (!filename || filename[0] == '\0') {
		printf("Error: Invalid filename.\n");
		return;
	}

	/* Skip output if errors exist */
	if (has_errors) {
		return;
	}

	/* Create base filename by removing .am extension */
	base_filename = my_strdup(filename);
	if (!base_filename) {
		printf("Error: Memory allocation failed for filename.\n");
		return;
	}
	if (strlen(base_filename) >= 3 && strcmp(base_filename + strlen(base_filename) - 3, ".am") == 0) {
		base_filename[strlen(base_filename) - 3] = '\0';
	}

	/* Construct output filenames */
	sprintf(ob_filename, "%s.ob", base_filename);
	sprintf(ent_filename, "%s.ent", base_filename);
	sprintf(ext_filename, "%s.ext", base_filename);
	free(base_filename);

	/* Write .ob file: code and data images */
	ob_file = fopen(ob_filename, "w");
	if (!ob_file) {
		printf("Error: Cannot open file %s for writing.\n", ob_filename);
		return;
	}
	convertToBase4(ICF - 100, icf_base4);
	convertToBase4(DCF, dcf_base4);
	fprintf(ob_file, "%s %s\n", icf_base4, dcf_base4);
	fprintf(ob_file, "\n");
	/* Write code image */
	current = code_image;
	address = 100;
	while (current) {
		convertToBase4(current->value, base4);
		convertToBase4(address, address_base4);
		fprintf(ob_file, "%s %s\n", address_base4, base4);
		current = current->next;
		address++;
	}
	/* Write data image */
	current = data_image;
	while (current) {
		convertToBase4(current->value, base4);
		convertToBase4(address, address_base4);
		fprintf(ob_file, "%s %s\n", address_base4, base4);
		current = current->next;
		address++;
	}
	fclose(ob_file);

	/* Write .ent file for entry symbols */
	resetSymbolIterator();
	symbol = lookupSymbol(NULL);
	while (symbol) {
		if (symbol->is_entry) {
			if (!has_entries) {
				ent_file = fopen(ent_filename, "w");
				if (!ent_file) {
					printf("Error: Cannot open file %s for writing.\n", ent_filename);
					return;
				}
				has_entries = 1;
			}
			adjusted_address = (symbol->type == DATA) ? symbol->address + ICF : symbol->address;
			convertToBase4(adjusted_address, base4);
			fprintf(ent_file, "%s %s\n", symbol->name, base4);
		}
		symbol = lookupSymbol(NULL);
	}
	if (has_entries) {
		fclose(ent_file);
	}

	/* Write .ext file for external references */
	resetExternalRefIterator();
	ext_ref = NULL;
	while ((ext_ref = lookupExternalRef(ext_ref))) {
		if (!has_externals) {
			ext_file = fopen(ext_filename, "w");
			if (!ext_file) {
				printf("Error: Cannot open file %s for writing.\n", ext_filename);
				if (has_entries) fclose(ent_file);
				return;
			}
			has_externals = 1;
		}
		convertToBase4(ext_ref->address, base4);
		fprintf(ext_file, "%s %s\n", ext_ref->symbol_name, base4);
	}
	if (has_externals) {
		fclose(ext_file);
	}
}

/* Performs the second pass of the assembler, processing the .am file.
 * Resolves symbol addresses in the code image using the backpatch list,
 * processes .entry directives, and generates output files.
 * Parameters:
 *   filename - Name of the input .am file (const char *).
 * Returns:
 *   1 on success, 0 on failure (int).
 */
int secondPass(const char *filename) {
	FILE *file;                 /* Input file pointer */
	char line[MAX_LINE_LENGTH]; /* Current line buffer */
	char *line_ptr;            /* Pointer to current position in line */
	char instruction_name[MAX_INSTRUCTION_LENGTH + 1]; /* Instruction/directive name */
	char operand_buffer[MAX_LINE_LENGTH]; /* Buffer for operand */
	char *end;                 /* Pointer to end of parsed segment */
	int line_number;           /* Current line number */
	int has_errors;            /* Flag for errors during pass */
	Backpatch *bp;             /* Current backpatch entry */
	Symbol *symbol;            /* Current symbol */
	Word *current_word;        /* Current word in code image */
	int address;               /* Current address for backpatching */

	/* Validate filename */
	if (!filename || filename[0] == '\0') {
		printf("Error: Invalid filename.\n");
		return 0;
	}

	/* Open input file */
	file = fopen(filename, "r");
	if (!file) {
		printf("Error: Cannot open file %s for reading.\n", filename);
		return 0;
	}

	line_number = 0;
	has_errors = 0;
	/* Process each line */
	while (fgets(line, MAX_LINE_LENGTH, file)) {
		line_number++;
		line_ptr = line;
		while (isspace(*line_ptr)) line_ptr++;
		/* Skip empty or comment lines */
		if (*line_ptr == '\0' || *line_ptr == '\n' || *line_ptr == ';') continue;

		/* Skip labels */
		if (isalpha(*line_ptr) || *line_ptr == '_') {
			end = line_ptr;
			while (*end && (isalnum(*end) || *end == '_')) end++;
			if (*end == ':') {
				line_ptr = end + 1;
				while (isspace(*line_ptr)) line_ptr++;
			}
		}

		/* Extract instruction or directive name */
		instruction_name[0] = '\0';
		end = line_ptr;
		while (*end && !isspace(*end)) end++;
		if (end - line_ptr >= MAX_INSTRUCTION_LENGTH) {
			printf("Line %d: Error: Instruction or directive name too long.\n", line_number);
			has_errors = 1;
			continue;
		}
		strncpy(instruction_name, line_ptr, end - line_ptr);
		instruction_name[end - line_ptr] = '\0';
		line_ptr = end;
		while (isspace(*line_ptr)) line_ptr++;

		/* Skip data directives */
		if (strcmp(instruction_name, ".data") == 0 ||
		    strcmp(instruction_name, ".string") == 0 ||
		    strcmp(instruction_name, ".mat") == 0 ||
		    strcmp(instruction_name, ".extern") == 0) {
			continue;
		}

		/* Handle .entry directive */
		if (strcmp(instruction_name, ".entry") == 0) {
			extractAndTrimOperand(operand_buffer, line_ptr, MAX_LINE_LENGTH);
			if (operand_buffer[0] == '\0') {
				printf("Line %d: Error: Missing operand for .entry directive.\n", line_number);
				has_errors = 1;
				continue;
			}
			setEntrySymbol(operand_buffer, line_number);
			continue;
		}

		/* Instructions handled via backpatch list */
	}
	fclose(file);

	/* Resolve backpatch entries */
	bp = backpatch_list;
	while (bp) {
		symbol = lookupSymbol(bp->symbol_name);
		if (!symbol) {
			printf("Line %d: Error: Symbol '%s' not defined.\n", line_number, bp->symbol_name);
			has_errors = 1;
			bp = bp->next;
			continue;
		}
		/* Locate word in code image */
		current_word = code_image;
		address = 100;
		while (current_word && address < bp->address) {
			current_word = current_word->next;
			address++;
		}
		if (current_word && address == bp->address) {
			int effective_address = symbol->address;
			if (symbol->type == EXTERNAL) {
				addExternalRef(symbol->name, address);
				current_word->value = 0 | (1 << 0); /* ARE=01 for external */
			} else {
				if (symbol->type == DATA) {
					effective_address += ICF;
				}
				current_word->value = ((unsigned short)(effective_address & 0x3FF) << 2) | (2 << 0); /* ARE=10 */
			}
		} else {
			printf("Line %d: Error: Invalid backpatch address %d for symbol '%s'.\n", line_number, bp->address, bp->symbol_name);
			has_errors = 1;
		}
		bp = bp->next;
	}

	/* Generate output files */
	writeOutputFiles(filename, has_errors);

	/* Free resources */
	freeImage(&code_image);
	freeImage(&data_image);
	freeBackpatches();
	freeSymbols();
	freeExternalRefs();

	return !has_errors;
}
