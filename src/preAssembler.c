/* preAssembler.c: Implements the pre-assembler for macro expansion in a two-pass assembler.
 * Processes an input assembly file to identify and store macro definitions, then expands macro calls
 * by replacing them with their stored content in the output file. Performs validation checks for line
 * length and macro syntax to ensure correct processing.
 */

#include "preAssembler.h"

/* Performs the pre-assembler process, handling macro expansion.
 * Executes two passes: the first pass identifies and stores macro definitions in a macro table,
 * and the second pass replaces macro calls with their content in the output file.
 * Parameters:
 *   input_file_name - Name of the input assembly file to process (const char *).
 *   output_file_name - Name of the output file after macro expansion (const char *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on successful completion, FUNCTION_FAILED (0) if any error occurs.
 */
int preAssembler(const char *input_file_name, const char *output_file_name) {
	/* File pointers for input and output files */
	FILE *file_input = NULL;
	FILE *file_output = NULL;

	/* Buffer for reading lines from the input file */
	char line[MAX_LINE_LENGTH];

	/* Copy of the line for tokenizing */
	char line_copy[MAX_LINE_LENGTH];

	/* Pointers to store words extracted from the line */
	char *first_word;
	char *second_word;
	char *rest_line;

	/* Flag indicating the validity of macro-related operations */
	int valid;

	/* Current line number for error reporting */
	int num_line = 0;

	/* Flag to track if any error was found during the first pass */
	int found_error = 0;

	/* Pointer to a found macro object in the macro table */
	macro_object *found_macro = NULL;

	/* Table to hold all macro definitions */
	macro_table *macro_table;

	/* First Pass: Identifying and storing macro definitions */
	
	/* Allocate memory for the macro table */
	macro_table = malloc(sizeof(*macro_table));
	if (!macro_table) {
		printf("Error: Memory allocation failed for macro table.\n");
		return FUNCTION_FAILED;
	}
	/* Initialize the macro table */
	initMacroTable(macro_table);

	/* Open the input file for reading */
	file_input = fopen(input_file_name, "r");
	if (file_input == NULL) {
		fprintf(stderr, "Error: Could not open input file '%s'.\n", input_file_name);
		freeMacroTable(macro_table);
		return FUNCTION_FAILED;
	}

	/* Loop through each line of the input file */
	while (fgets(line, sizeof(line), file_input) != NULL) {
		num_line++;

		/* Check if the line exceeds the maximum allowed length */
		if (isLongLine(line, file_input)) {
			found_error = 1;
			printf("Error at line %d: Line exceeds the maximum length of 80 characters.\n", num_line);
			continue;
		}

		/* Skip empty or blank lines */
		if (line[0] == '\n' || line[0] == '\0') {
			continue;
		}

		/* Copy the line for tokenizing */
		strcpy(line_copy, line);
		first_word = getNextWord(line_copy, " \n\t");
		if (first_word == NULL) {
			continue;
		}

		/* Check if the first word is a known macro name */
		found_macro = findMacro(macro_table, first_word);
		if (found_macro != NULL) {
			rest_line = getNextWord(NULL, " \t\n");
			if (rest_line != NULL) {
				printf("Error at line %d: Invalid macro declaration.\n", num_line);
				found_error = 1;
				continue;
			}
			continue;
		}

		/* Check if the first word is "mcro" */
		if (strcmp(first_word, "mcro") == 0) {
			second_word = getNextWord(NULL, " \n\t");
			rest_line = getNextWord(NULL, " \t\n");
			if (rest_line != NULL) {
				printf("Error at line %d: Invalid macro setting.\n", num_line);
				found_error = 1;
				continue;
			}
			if (second_word != NULL) {
				/* Validate the macro name */
				if (!isValidNameMacro(second_word)) {
					printf("Error at line %d: Invalid macro name.\n", num_line);
					found_error = 1;
					continue;
				}

				/* Add the new macro to the table */
				if ((valid = addMacro(macro_table, second_word, file_input, &num_line)) != FUNCTION_SUCCEEDED) {
					if (valid == MACRO_END_ERROR) {
						printf("Error at line %d: Incorrect macro termination.\n", num_line);
					} else {
						printf("Error: Memory allocation failed for macro.\n");
					}
					freeMacroTable(macro_table);
					fclose(file_input);
					return FUNCTION_FAILED;
				}
			} else {
				printf("Error at line %d: Missing macro name.\n", num_line);
				found_error = 1;
			}
		}
	}

	/* If any errors were found in the first pass, stop the process */
	if (found_error) {
		freeMacroTable(macro_table);
		fclose(file_input);
		return FUNCTION_FAILED;
	}

	/* Open the output file for writing */
	file_output = fopen(output_file_name, "w");
	if (file_output == NULL) {
		fprintf(stderr, "Error: Could not open output file '%s'.\n", output_file_name);
		fclose(file_input);
		freeMacroTable(macro_table);
		return FUNCTION_FAILED;
	}

	/* Second Pass: Expanding macros and writing to output file */

	/* Reset the file pointer to the beginning of the input file */
	rewind(file_input);

	/* Loop through each line again */
	while (fgets(line, sizeof(line), file_input) != NULL) {
		/* Skip empty lines */
		if (line[0] == '\n' || line[0] == '\0') {
			continue;
		}

		/* Copy the line for tokenizing */
		strcpy(line_copy, line);
		first_word = getNextWord(line_copy, " \n\t");
		if (first_word == NULL) {
			continue;
		}

		/* Check if the first word is a macro name */
		found_macro = findMacro(macro_table, first_word);
		if (found_macro != NULL) {
			/* Write the macro's content to the output file */
			writeContentMacro(file_output, found_macro);
		} else {
			/* If it's "mcro", skip the entire macro definition */
			if (strcmp(first_word, "mcro") == 0) {
				while (fgets(line, sizeof(line), file_input)) {
					strcpy(line_copy, line);
					first_word = getNextWord(line_copy, " \n\t");
					if (first_word && strcmp(first_word, "mcroend") == 0) {
						break;
					}
				}
			} else {
				/* Copy the line to the output file */
				fputs(line, file_output);
			}
		}
	}

	/* Clean up resources */
	freeMacroTable(macro_table);
	fclose(file_input);
	fclose(file_output);

	return FUNCTION_SUCCEEDED;
}
