/* assembler.c: Main program for the assembler, handling pre-assembler, first pass, and second pass.
 * Processes multiple input files, generates .am files, and produces output files (.ob, .ent, .ext).
 */

#include <stdio.h>
#include <string.h>
#include "preAssembler.h"
#include "firstPass.h"
#include "secondPass.h"
#include "symbols.h" /* Added to include declarations for freeBackpatches, freeSymbols, and freeExternalRefs */

/* Maximum length for filenames, including extension and null terminator.
 * Matches FILE_NAME_MAX_LEN from preAssembler.h to ensure consistency.
 */
#define MAX_FILENAME_LENGTH 256

/* Resets global state for processing a new file.
 * Clears code and data images, symbol table, backpatches, and external references
 * to ensure no residual data affects the processing of the next file.
 */
void resetAssemblerState(void);

/* Main function: Entry point for the assembler program.
 * Processes multiple assembly input files provided as command-line arguments.
 * For each file, performs the following steps:
 * 1. Runs the pre-assembler to generate a .am file.
 * 2. Executes the first pass to build code and data images and populate the symbol table.
 * 3. Executes the second pass to generate output files (.ob, .ent, .ext).
 * Handles errors and ensures proper cleanup of resources to prevent memory leaks.
 * Parameters:
 *   argc - Number of command-line arguments, including the program name.
 *   argv - Array of strings containing the command-line arguments, where argv[1] to argv[argc-1]
 *          are the base names of input files (without .as extension).
 * Returns:
 *   0 on successful completion, 1 if no input files are provided.
 */
int main(int argc, char *argv[]) {
	int i;
	/* Buffer for input filename (with .as extension) */
	char input_filename[MAX_FILENAME_LENGTH];
	/* Buffer for pre-assembler output filename (with .am extension) */
	char am_filename[MAX_FILENAME_LENGTH];
	/* Stores the result of the pre-assembler process */
	int pre_assembler_result;

	/* Check if input files were provided */
	if (argc < 2) {
		printf("Error: No input files provided.\n");
		return 1;
	}

	/* Iterate over each input file provided in the command-line arguments */
	for (i = 1; i < argc; i++) {
		/* Reset global state before processing a new file to prevent data contamination */
		resetAssemblerState();

		/* Generate input and output filenames by appending .as and .am extensions */
		if (strlen(argv[i]) + 4 > MAX_FILENAME_LENGTH - 1) {
			printf("Error: Filename %s is too long.\n", argv[i]);
			continue; /* Skip to the next file */
		}
		/* Construct input filename by appending .as to the provided base name */
		sprintf(input_filename, "%s.as", argv[i]);
		/* Construct pre-assembler output filename by appending .am to the provided base name */
		sprintf(am_filename, "%s.am", argv[i]);

		/* Run pre-assembler to process macros and generate the .am file */
		pre_assembler_result = preAssembler(input_filename, am_filename);
		if (pre_assembler_result != FUNCTION_SUCCEEDED) {
			/* Handle specific pre-assembler errors */
			if (pre_assembler_result == MACRO_END_ERROR) {
				printf("Pre-assembler failed for %s: Incorrect macro termination.\n", input_filename);
			} else if (pre_assembler_result == MEMORY_ERROR) {
				printf("Pre-assembler failed for %s: Memory allocation error.\n", input_filename);
			} else {
				printf("Pre-assembler failed for %s: Unknown error.\n", input_filename);
			}
			continue; /* Skip to the next file on pre-assembler failure */
		}

		/* Run first pass to process the .am file, building code/data images and symbol table */
		if (!firstPass(am_filename)) {
			printf("First pass failed for %s\n", am_filename);
			/* Clean up resources to prevent memory leaks */
			freeImage(&code_image);
			freeImage(&data_image);
			freeBackpatches();
			freeSymbols();
			freeExternalRefs();
			continue; /* Skip to the next file on first pass failure */
		}

		/* Run second pass to generate final output files (.ob, .ent, .ext) */
		if (!secondPass(am_filename)) {
			printf("Second pass failed for %s\n", am_filename);
			/* Clean up resources to prevent memory leaks */
			freeImage(&code_image);
			freeImage(&data_image);
			freeBackpatches();
			freeSymbols();
			freeExternalRefs();
			continue; /* Skip to the next file on second pass failure */
		}

		/* Report successful processing of the input file */
		printf("Successfully processed %s\n", input_filename);
	}

	/* Return 0 to indicate successful program execution */
	return 0;
}
