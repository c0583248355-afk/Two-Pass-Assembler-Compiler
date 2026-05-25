/* preAssemblerFunctions.c: Implements helper functions for managing macros and file content in the pre-assembler.
 * Provides functions for creating, resizing, and freeing macro tables and macro objects, as well as utility functions
 * for validating macro names and processing file content during macro expansion.
 */

#include "preAssembler.h"

/* Functions for the Macro Table */

/* Initializes a macro table.
 * Sets up the macro table with initial capacity and default values.
 * Parameters:
 *   table - Pointer to the macro table to initialize (macro_table *).
 * Returns:
 *   None (void). Prints an error message on memory allocation failure.
 */
void initMacroTable(macro_table *table) {
	/* Allocate initial memory for the array of macro objects */
	table->macro = malloc(sizeof(macro_object));
	if (table->macro == NULL) {
		printf("Error: Memory allocation failed for macro table.\n");
	}
	table->num_macro = 0;
	table->capacity = 0;
}

/* Resizes the macro table to accommodate more macros.
 * Increases the capacity of the macro array when needed.
 * Parameters:
 *   table - Pointer to the macro table to resize (macro_table *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MEMORY_ERROR (2) on allocation failure (int).
 */
int resizeMacroTable(macro_table *table) {
	/* New capacity for the macro array */
	int new_capacity;
	/* Pointer to the reallocated macro array */
	macro_object *new_macro;
	if (table->capacity == 0) {
		new_capacity = ADD_CAPACITY;
	} else {
		new_capacity = table->capacity + ADD_CAPACITY;
	}

	/* Reallocate memory for the new capacity */
	new_macro = realloc(table->macro, new_capacity * sizeof(macro_object));
	if (new_macro == NULL) {
		perror("Error: Failed to reallocate memory for macro table");
		return MEMORY_ERROR;
	}
	table->macro = new_macro;
	table->capacity = new_capacity;
	return FUNCTION_SUCCEEDED;
}

/* Adds a new macro to the macro table.
 * Reads the macro content from the input file and stores it in the table.
 * Parameters:
 *   table - Pointer to the macro table (macro_table *).
 *   name - Name of the macro to add (const char *).
 *   file_input_stream - Input file stream for reading macro content (FILE *).
 *   num_line - Pointer to the current line number for error reporting (int *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MACRO_END_ERROR (-1) or MEMORY_ERROR (2) on failure (int).
 */
int addMacro(macro_table *table, const char *name, FILE *file_input_stream, int *num_line) {
	/* Pointer to the new macro object */
	macro_object *new_macro;
	/* Flag for validation of macro content */
	int valid;
	/* Check if the table needs to be resized */
	if (table->num_macro == table->capacity) {
		if (resizeMacroTable(table) == MEMORY_ERROR) {
			return MEMORY_ERROR;
		}
	}
	new_macro = &(table->macro[table->num_macro]);
	initMacro(new_macro);
	strcpy(new_macro->name, name);
	/* Save the content of the macro from the file */
	if ((valid = saveContentMacro(new_macro, file_input_stream, num_line)) == MEMORY_ERROR) {
		freeMacro(new_macro);
		return FUNCTION_FAILED;
	} else if (valid == MACRO_END_ERROR) {
		return MACRO_END_ERROR;
	}
	table->num_macro++;
	return FUNCTION_SUCCEEDED;
}

/* Searches for a macro in the macro table by name.
 * Iterates through the macro table to find a macro with the specified name.
 * Parameters:
 *   table - Pointer to the macro table (macro_table *).
 *   name - Name of the macro to find (const char *).
 * Returns:
 *   Pointer to the found macro (macro_object *), or NULL if not found.
 */
macro_object *findMacro(macro_table *table, const char *name) {
	/* Loop counter for iterating through macros */
	int i;
	for (i = 0; i < table->num_macro; i++) {
		if (strcmp(table->macro[i].name, name) == 0) {
			return &(table->macro[i]);
		}
	}
	return NULL;
}

/* Frees all memory allocated for the macro table.
 * Deallocates all macros and their content, then frees the table itself.
 * Parameters:
 *   table - Pointer to the macro table to free (macro_table *).
 * Returns:
 *   None (void).
 */
void freeMacroTable(macro_table *table) {
	/* Loop counter for iterating through macros */
	int i;
	for (i = 0; i < table->num_macro; i++) {
		freeMacro(&(table->macro[i]));
	}
	free(table->macro);
	free(table);
}

/* Functions for Macro Object */

/* Initializes a single macro object.
 * Sets up the macro with default values and initial content capacity.
 * Parameters:
 *   macro - Pointer to the macro object to initialize (macro_object *).
 * Returns:
 *   None (void).
 */
void initMacro(macro_object *macro) {
	macro->name[0] = '\0';
	macro->content = NULL;
	macro->num_line_content = 0;
	macro->capacity_line_content = 0;
}

/* Resizes the content array of a macro object.
 * Increases the capacity of the content array to store more lines.
 * Parameters:
 *   macro - Pointer to the macro object to resize (macro_object *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MEMORY_ERROR (2) on allocation failure (int).
 */
int resizeMacroContent(macro_object *macro) {
	/* New capacity for the content array */
	int new_capacity;
	/* Pointer to the reallocated content array */
	char **new_content;
	if (macro->capacity_line_content == 0) {
		new_capacity = ADD_CAPACITY;
	} else {
		new_capacity = macro->capacity_line_content + ADD_CAPACITY;
	}

	/* Reallocate memory for the new content capacity */
	new_content = realloc(macro->content, new_capacity * sizeof(char *));
	if (new_content == NULL) {
		printf("Error: Failed to reallocate memory for macro content array.\n");
		return MEMORY_ERROR;
	}
	macro->content = new_content;
	macro->capacity_line_content = new_capacity;
	return FUNCTION_SUCCEEDED;
}

/* Reads the content of a macro from the input file stream and saves it.
 * Processes lines until 'mcroend' and stores them in the macro's content array.
 * Parameters:
 *   macro - Pointer to the macro object to storeevano store content (macro_object *).
 *   input_file_stream - Input file stream for reading macro content (FILE *).
 *   num_line - Pointer to the current line number for error reporting (int *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MACRO_END_ERROR (-1) or MEMORY_ERROR (2) on failure (int).
 */
int saveContentMacro(macro_object *macro, FILE *input_file_stream, int *num_line) {
	/* Buffer for reading lines */
	char line_content[MAX_LINE_LENGTH];
	/* Copy of the line for tokenizing */
	char line_content_copy[MAX_LINE_LENGTH];
	/* Pointer to the next word */
	char *word;
	/* Pointer to the rest of the line */
	char *rest_line;
	while (fgets(line_content, sizeof(line_content), input_file_stream) != NULL) {
		(*num_line)++;
		strcpy(line_content_copy, line_content);
		word = getNextWord(line_content_copy, " \n\t");
		/* Check for the macro termination keyword "mcroend" */
		if (word != NULL && strcmp(word, "mcroend") == 0) {
			rest_line = getNextWord(NULL, " \n\t");
			if (rest_line != NULL) {
				return MACRO_END_ERROR;
			}
			return FUNCTION_SUCCEEDED;
		}
		if (word == NULL) {
			continue;
		}
		/* Add the line to the macro's content array */
		if (addLineContent(macro, line_content) == MEMORY_ERROR) {
			freeMacro(macro);
			return MEMORY_ERROR;
		}
	}
	/* If the loop ends without finding "mcroend", it's an error */
	return MACRO_END_ERROR;
}

/* Adds a single line to a macro's content array.
 * Allocates memory for the line and appends it to the macro's content.
 * Parameters:
 *   macro - Pointer to the macro object (macro_object *).
 *   line_content - The line to add to the macro's content (char *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MEMORY_ERROR (2) on allocation failure (int).
 */
int addLineContent(macro_object *macro, char *line_content) {
	if (macro->num_line_content == macro->capacity_line_content) {
		/* Check if the content array needs resizing */
		if (resizeMacroContent(macro) == MEMORY_ERROR) {
			return MEMORY_ERROR;
		}
	}
	/* Allocate memory for the new line string */
	macro->content[macro->num_line_content] = malloc(MAX_LINE_LENGTH);
	if (macro->content[macro->num_line_content] == NULL) {
		perror("Error: Failed to allocate memory for macro content line");
		return MEMORY_ERROR;
	}
	/* Copy the content and update the line count */
	strcpy(macro->content[macro->num_line_content], line_content);
	macro->num_line_content++;
	return FUNCTION_SUCCEEDED;
}

/* Validates a macro name.
 * Checks if the name is valid and not a reserved keyword.
 * Parameters:
 *   name - The macro name to validate (const char *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) if the name is valid, FUNCTION_FAILED (0) otherwise (int).
 */
int isValidNameMacro(const char *name) {
	/* Array of reserved keywords that cannot be used as macro names */
	static char *save_word_table[] = {
		"mov", "cmp", "add", "sub",
		"not", "clr", "lea", "inc",
		"dec", "jmp", "bne", "red",
		"prn", "jsr", "rts", "stop",
		"data", "string", "mat", "entry", "extern",
		"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7"
	};
	/* Loop counter for checking reserved keywords */
	int i;
	/* Check if the name exceeds the maximum length */
	if (strlen(name) > MAX_NAME_MACRO_LENGTH) {
		return FUNCTION_FAILED;
	}
	/* Check if the first character is alphabetic */
	if (!isalpha(name[0])) {
		return FUNCTION_FAILED;
	}
	/* Check if the remaining characters are alphanumeric or underscore */
	if (strlen(name) > 1) {
		for (i = 1; name[i] != '\0'; i++) {
			if (!isalnum(name[i]) && name[i] != '_') {
				return FUNCTION_FAILED;
			}
		}
	}
	/* Check if the name is a reserved keyword */
	for (i = 0; i < NUM_SAVE_WORD; i++) {
		if (strcmp(save_word_table[i], name) == 0) {
			return FUNCTION_FAILED;
		}
	}
	return FUNCTION_SUCCEEDED;
}

/* Writes a macro's content to the output file.
 * Outputs all lines stored in the macro's content array.
 * Parameters:
 *   out_file - Output file stream to write to (FILE *).
 *   macro - Pointer to the macro object (macro_object *).
 * Returns:
 *   None (void).
 */
void writeContentMacro(FILE *out_file, macro_object *macro) {
	/* Loop counter for iterating through content lines */
	int i;
	for (i = 0; i < macro->num_line_content; i++) {
		fprintf(out_file, "%s", macro->content[i]);
	}
}

/* Frees all memory allocated for a single macro object.
 * Deallocates the macro's content array and resets its fields.
 * Parameters:
 *   macro - Pointer to the macro object to free (macro_object *).
 * Returns:
 *   None (void).
 */
void freeMacro(macro_object *macro) {
	/* Loop counter for freeing content lines */
	int i;
	for (i = 0; i < macro->num_line_content; i++) {
		free(macro->content[i]);
	}
	free(macro->content);
}

/* General Utility Functions */

/* Extracts the next word from a string using specified delimiters.
 * Tokenizes a string to retrieve the next word.
 * Parameters:
 *   sentence - The input string to tokenize (char *), or NULL to continue from previous call.
 *   delimiter - The delimiter characters for tokenization (const char *).
 * Returns:
 *   Pointer to the next word (char *), or NULL if no more words are found.
 */
char *getNextWord(char *sentence, const char *delimiter) {
	return strtok(sentence, delimiter);
}

/* Checks if a line exceeds the maximum allowed length.
 * Validates the length of a line in the input file.
 * Parameters:
 *   line - The line to check (char *).
 *   file_input - Input file stream for additional line reading if needed (FILE *).
 * Returns:
 *   1 if the line is too long, 0 otherwise (int).
 */
int isLongLine(char *line, FILE *file_input) {
	/* Character buffer for reading additional input */
	char c;
	/* Check if the line is at maximum length and doesn't end with a newline */
	if (strlen(line) >= MAX_LINE_LENGTH - 1 && line[MAX_LINE_LENGTH - 2] != '\n') {
		/* Read and discard the rest of the line from the file */
		while ((c = fgetc(file_input)) != '\n' && c != EOF);
		return 1;
	}
	return 0;
}
