/* preAssembler.h: Header file for the pre-assembler module of a two-pass assembler.
 * Defines constants, data structures, and function prototypes for macro expansion in assembly code.
 * Supports the processing of macro definitions and their replacement in the output file.
 */

#ifndef PREASSEMBLER_H
#define PREASSEMBLER_H

/* Standard library includes for file handling, string operations, and memory management */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* Constants */

/* Maximum line length for input assembly code, including null terminator */
#define MAX_LINE_LENGTH 82

/* Maximum length for a macro name, including null terminator */
#define MAX_NAME_MACRO_LENGTH 31

/* Maximum length for a file name, including null terminator */
#define FILE_NAME_MAX_LEN 256

/* Number of reserved keywords that cannot be used as macro names */
#define NUM_SAVE_WORD 29

/* Number of slots to add to dynamic arrays when resizing is needed */
#define ADD_CAPACITY 1

/* Return value indicating a memory allocation failure */
#define MEMORY_ERROR 2

/* Return value indicating that a function completed successfully */
#define FUNCTION_SUCCEEDED 1

/* Return value indicating that a function failed to complete */
#define FUNCTION_FAILED 0

/* Return value indicating an error with macro termination (e.g., incorrect 'mcroend' syntax) */
#define MACRO_END_ERROR -1

/* Data Structures */

/* macro_object: Structure representing a single macro.
 * Stores the macro's name and its content as a dynamic array of lines.
 */
typedef struct {
	char name[MAX_NAME_MACRO_LENGTH]; /* Name of the macro */
	char **content;                   /* Dynamic array of strings, each a line of the macro's content */
	int num_line_content;             /* Current number of lines in the macro's content */
	int capacity_line_content;        /* Allocated capacity of the content array */
} macro_object;

/* macro_table: Structure representing a table of macros.
 * Stores a dynamic array of macro objects and tracks the number of macros.
 */
typedef struct {
	macro_object *macro; /* Dynamic array of macro_object structures */
	int num_macro;       /* Current number of macros in the table */
	int capacity;        /* Allocated capacity of the macro array */
} macro_table;

/* Function Prototypes */

/* Performs the pre-assembler process, handling macro expansion.
 * Processes an input assembly file to expand macros and produce an output file.
 * Parameters:
 *   input_file_name - Name of the input assembly file (const char *).
 *   output_file_name - Name of the output file after macro expansion (const char *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, FUNCTION_FAILED (0) on failure (int).
 */
int preAssembler(const char *input_file_name, const char *output_file_name);

/* Initializes a macro table.
 * Sets up the macro table with initial capacity and default values.
 * Parameters:
 *   table - Pointer to the macro table to initialize (macro_table *).
 * Returns:
 *   None (void).
 */
void initMacroTable(macro_table *table);

/* Resizes the macro table to accommodate more macros.
 * Increases the capacity of the macro array when needed.
 * Parameters:
 *   table - Pointer to the macro table to resize (macro_table *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MEMORY_ERROR (2) on allocation failure (int).
 */
int resizeMacroTable(macro_table *table);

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
int addMacro(macro_table *table, const char *name, FILE *file_input_stream, int *num_line);

/* Finds a macro in the macro table by name.
 * Searches for a macro with the specified name.
 * Parameters:
 *   table - Pointer to the macro table (macro_table *).
 *   name - Name of the macro to find (const char *).
 * Returns:
 *   Pointer to the found macro (macro_object *), or NULL if not found.
 */
macro_object *findMacro(macro_table *table, const char *name);

/* Frees the memory of the macro table.
 * Deallocates all macros and their content to prevent memory leaks.
 * Parameters:
 *   table - Pointer to the macro table to free (macro_table *).
 * Returns:
 *   None (void).
 */
void freeMacroTable(macro_table *table);

/* Initializes a single macro object.
 * Sets up the macro with default values and initial content capacity.
 * Parameters:
 *   macro - Pointer to the macro object to initialize (macro_object *).
 * Returns:
 *   None (void).
 */
void initMacro(macro_object *macro);

/* Resizes the content array of a macro object.
 * Increases the capacity of the content array when needed.
 * Parameters:
 *   macro - Pointer to the macro object to resize (macro_object *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MEMORY_ERROR (2) on allocation failure (int).
 */
int resizeMacroContent(macro_object *macro);

/* Saves the content of a macro from the input file.
 * Reads lines from the input file until 'mcroend' and stores them in the macro.
 * Parameters:
 *   macro - Pointer to the macro object to store content (macro_object *).
 *   input_file_stream - Input file stream for reading macro content (FILE *).
 *   num_line - Pointer to the current line number for error reporting (int *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MACRO_END_ERROR (-1) or MEMORY_ERROR (2) on failure (int).
 */
int saveContentMacro(macro_object *macro, FILE *input_file_stream, int *num_line);

/* Adds a single line to a macro's content array.
 * Appends a new line to the macro's content.
 * Parameters:
 *   macro - Pointer to the macro object (macro_object *).
 *   line_content - The line to add to the macro's content (char *).
 * Returns:
 *   FUNCTION_SUCCEEDED (1) on success, MEMORY_ERROR (2) on allocation failure (int).
 */
int addLineContent(macro_object *macro, char *line_content);

/* Validates a macro name.
 * Checks if the macro name is valid and not a reserved keyword.
 * Parameters:
 *   name - The macro name to validate (const char *).
 * Returns:
 *   1 if the name is valid, 0 otherwise (int).
 */
int isValidNameMacro(const char *name);

/* Writes a macro's content to the output file.
 * Outputs all lines stored in the macro's content array.
 * Parameters:
 *   out_file - Output file stream to write to (FILE *).
 *   macro - Pointer to the macro object (macro_object *).
 * Returns:
 *   None (void).
 */
void writeContentMacro(FILE *out_file, macro_object *macro);

/* Frees the memory of a single macro object.
 * Deallocates the macro's content array and resets its fields.
 * Parameters:
 *   macro - Pointer to the macro object to free (macro_object *).
 * Returns:
 *   None (void).
 */
void freeMacro(macro_object *macro);

/* Extracts the next word from a string using specified delimiters.
 * Tokenizes a string to retrieve the next word.
 * Parameters:
 *   sentence - The input string to tokenize (char *), or NULL to continue from previous call.
 *   delimiter - The delimiter characters for tokenization (const char *).
 * Returns:
 *   Pointer to the next word (char *), or NULL if no more words are found.
 */
char *getNextWord(char *sentence, const char *delimiter);

/* Checks if a line exceeds the maximum allowed length.
 * Validates the length of a line in the input file.
 * Parameters:
 *   line - The line to check (char *).
 *   file_input - Input file stream for additional line reading if needed (FILE *).
 * Returns:
 *   1 if the line is too long, 0 otherwise (int).
 */
int isLongLine(char *line, FILE *file_input);

#endif /* PREASSEMBLER_H */
