/* symbols.c: Manages the symbol table, external references, and backpatch list for the assembler.
 * Provides functions to add, look up, and free symbols, external references, and backpatches.
 * Ensures proper memory management and validation of symbol names to support assembler operations.
 */

#define DEBUG 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "symbols.h"

/* SymbolNode: Structure for a symbol table entry as a node in a linked list.
 * Stores symbol data and a pointer to the next node for efficient traversal.
 */
typedef struct SymbolNode {
	Symbol symbol;           /* Symbol data: name, address, type, and entry status */
	struct SymbolNode *next; /* Pointer to the next symbol node in the linked list */
} SymbolNode;

/* symbol_table: Linked list of symbols, storing all defined symbols in the program */
static SymbolNode *symbol_table = NULL;
/* symbol_count: Tracks the number of symbols in the symbol table */
static int symbol_count = 0;
/* external_refs: Linked list of external references, used for externally defined symbols */
static ExternalRef *external_refs = NULL;
/* backpatch_list: Linked list of unresolved symbol references for resolution in the second pass */
Backpatch *backpatch_list = NULL;

/* Prints debug messages if DEBUG is defined.
 * Formats and outputs variable arguments to assist with debugging during development.
 * Parameters:
 *   format - Format string for the debug message (const char *).
 *   ... - Variable arguments for the format string.
 * Returns:
 *   None (void).
 */
void debugPrint(const char *format, ...) {
#ifdef DEBUG
	va_list args; /* Variable argument list for formatting */
	va_start(args, format);
	vprintf(format, args);
	va_end(args);
#endif
}

/* Duplicates a string, allocating memory for a new copy.
 * Creates a new string to ensure independent memory management for symbol names.
 * Parameters:
 *   str - The input string to duplicate (const char *).
 * Returns:
 *   Pointer to the newly allocated string (char *), or NULL on memory allocation failure.
 */
char *my_strdup(const char *str) {
	char *new_str; /* New string pointer for the duplicated string */
	int len = strlen(str) + 1; /* Length including null terminator */
	new_str = (char *)malloc(len);
	if (!new_str) return NULL;
	strcpy(new_str, str);
	return new_str;
}

/* Validates a symbol name according to assembler rules.
 * Ensures the name starts with a letter or underscore, contains only alphanumeric characters
 * or underscores, and does not exceed the maximum label length.
 * Parameters:
 *   name - The symbol name to validate (const char *).
 * Returns:
 *   1 if the name is valid, 0 otherwise (int).
 */
static int isValidSymbolName(const char *name) {
	int i;
	/* Check for null, empty, or overly long names */
	if (!name || name[0] == '\0' || strlen(name) > MAX_LABEL_LENGTH) {
		return 0;
	}
	/* First character must be a letter or underscore */
	if (!isalpha(name[0]) && name[0] != '_') {
		return 0;
	}
	/* Remaining characters must be alphanumeric or underscore */
	for (i = 1; name[i]; i++) {
		if (!isalnum(name[i]) && name[i] != '_') {
			return 0;
		}
	}
	return 1;
}

/* Adds a new symbol to the symbol table.
 * Validates the symbol name, checks for duplicates, and allocates memory for the new symbol.
 * Appends the symbol to the linked list and updates the symbol count.
 * Parameters:
 *   name - The name of the symbol to add (const char *).
 *   address - The memory address of the symbol (int).
 *   type - The type of the symbol (CODE, DATA, or EXTERNAL) (SymbolType).
 * Returns:
 *   1 on success, 0 on failure (int).
 */
int addSymbol(const char *name, int address, SymbolType type) {
	SymbolNode *new_node; /* New symbol node for the table */
	SymbolNode *current;  /* Current node for traversal */

	/* Validate symbol name */
	if (!isValidSymbolName(name)) {
		printf("Error: Invalid symbol name '%s'.\n", name ? name : "(null)");
		return 0;
	}
	/* Check for duplicate symbols */
	if (lookupSymbol(name)) {
		printf("Error: Symbol '%s' already defined.\n", name);
		return 0;
	}
	/* Allocate new node */
	new_node = (SymbolNode *)malloc(sizeof(SymbolNode));
	if (!new_node) {
		printf("Error: Memory allocation failed for symbol node.\n");
		return 0;
	}
	/* Allocate and copy symbol name */
	new_node->symbol.name = my_strdup(name);
	if (!new_node->symbol.name) {
		printf("Error: Memory allocation failed for symbol name '%s'.\n", name);
		free(new_node);
		return 0;
	}
	new_node->symbol.address = address;
	new_node->symbol.type = type;
	new_node->symbol.is_entry = 0;
	new_node->next = NULL;

	/* Add to symbol table */
	if (symbol_table == NULL) {
		symbol_table = new_node;
	} else {
		current = symbol_table;
		while (current->next) {
			current = current->next;
		}
		current->next = new_node;
	}
	symbol_count++;
	return 1;
}

/* Looks up a symbol by name or iterates through the symbol table.
 * Supports both searching for a specific symbol by name and iterating through all symbols.
 * Parameters:
 *   name - The name of the symbol to find (const char *), or NULL to iterate.
 * Returns:
 *   Pointer to the found symbol (Symbol *), or NULL if not found or at end of iteration.
 */
Symbol *lookupSymbol(const char *name) {
	static SymbolNode *current = NULL; /* Iterator for symbol table traversal */
	SymbolNode *node;

	if (name) {
		/* Validate name */
		if (!isValidSymbolName(name)) {
			return NULL;
		}
		/* Search for matching symbol */
		for (node = symbol_table; node; node = node->next) {
			if (strcmp(node->symbol.name, name) == 0) {
				return &node->symbol;
			}
		}
		return NULL;
	} else {
		/* Iterate through symbols */
		if (!current) {
			current = symbol_table;
		} else {
			current = current->next;
		}
		return current ? &current->symbol : NULL;
	}
}

/* Resets the symbol table iterator for traversal.
 * Prepares the iterator to start from the beginning of the symbol table.
 * Parameters:
 *   None.
 * Returns:
 *   None (void).
 */
void resetSymbolIterator(void) {
	lookupSymbol(NULL);
}

/* Marks a symbol as an entry point.
 * Validates the symbol name and ensures it exists before marking it as an entry.
 * Parameters:
 *   name - The name of the symbol to mark as entry (const char *).
 *   line_number - Current line number for error reporting (int).
 * Returns:
 *   None (void). Prints error messages if the symbol is invalid or not found.
 */
void setEntrySymbol(const char *name, int line_number) {
	Symbol *symbol; /* Symbol to mark as entry */
	/* Validate symbol name */
	if (!isValidSymbolName(name)) {
		printf("Line %d: Error: Invalid symbol name '%s' for .entry.\n", line_number, name ? name : "(null)");
		return;
	}
	symbol = lookupSymbol(name);
	if (!symbol) {
		printf("Line %d: Error: Symbol '%s' not defined for .entry.\n", line_number, name);
		return;
	}
	symbol->is_entry = 1;
}

/* Adds an external reference to the external_refs list.
 * Validates the symbol name and allocates memory for the reference, appending it to the list.
 * Parameters:
 *   symbol_name - The name of the external symbol (const char *).
 *   address - The memory address where the symbol is referenced (int).
 * Returns:
 *   None (void). Exits on memory allocation failure or prints errors for invalid names.
 */
void addExternalRef(const char *symbol_name, int address) {
	ExternalRef *new_ref; /* New external reference node */
	ExternalRef *current; /* Current reference for traversal */
	/* Validate symbol name */
	if (!isValidSymbolName(symbol_name)) {
		printf("Error: Invalid symbol name '%s' for external reference.\n", symbol_name ? symbol_name : "(null)");
		return;
	}
	/* Allocate new reference */
	new_ref = (ExternalRef *)malloc(sizeof(ExternalRef));
	if (!new_ref) {
		printf("Error: Memory allocation failed for external reference.\n");
		exit(1);
	}
	/* Copy symbol name */
	new_ref->symbol_name = my_strdup(symbol_name);
	if (!new_ref->symbol_name) {
		printf("Error: Memory allocation failed for symbol name '%s'.\n", symbol_name);
		free(new_ref);
		return;
	}
	new_ref->address = address;
	new_ref->next = NULL;
	/* Add to external references list */
	if (external_refs == NULL) {
		external_refs = new_ref;
	} else {
		current = external_refs;
		while (current->next) {
			current = current->next;
		}
		current->next = new_ref;
	}
}

/* Iterates through external references.
 * Supports sequential access to external references for processing in the second pass.
 * Parameters:
 *   current - The current external reference node (ExternalRef *), or NULL to start iteration.
 * Returns:
 *   Pointer to the next external reference (ExternalRef *), or NULL if at the end.
 */
ExternalRef *lookupExternalRef(ExternalRef *current) {
	static ExternalRef *next = NULL; /* Iterator for external references */
	if (current == NULL) {
		next = external_refs;
	} else {
		next = current->next;
	}
	return next;
}

/* Resets the external reference iterator for traversal.
 * Prepares the iterator to start from the beginning of the external references list.
 * Parameters:
 *   None.
 * Returns:
 *   None (void).
 */
void resetExternalRefIterator(void) {
	lookupExternalRef(NULL);
}

/* Adds a backpatch entry for unresolved symbol references.
 * Validates the symbol name and allocates memory for the backpatch, appending it to the list.
 * Parameters:
 *   address - The memory address requiring backpatching (int).
 *   symbol_name - The name of the unresolved symbol (const char *).
 * Returns:
 *   None (void). Exits on memory allocation failure or prints errors for invalid names.
 */
void addBackpatch(int address, const char *symbol_name) {
	Backpatch *new_patch; /* New backpatch entry node */
	Backpatch *current;   /* Current backpatch for traversal */
	/* Validate symbol name */
	if (!isValidSymbolName(symbol_name)) {
		printf("Error: Invalid symbol name '%s' for backpatch.\n", symbol_name ? symbol_name : "(null)");
		return;
	}
	/* Allocate new backpatch */
	new_patch = (Backpatch *)malloc(sizeof(Backpatch));
	if (!new_patch) {
		printf("Error: Memory allocation failed for backpatch.\n");
		exit(1);
	}
	/* Copy symbol name */
	new_patch->symbol_name = my_strdup(symbol_name);
	if (!new_patch->symbol_name) {
		printf("Error: Memory allocation failed for symbol name '%s'.\n", symbol_name);
		free(new_patch);
		return;
	}
	new_patch->address = address;
	new_patch->next = NULL;
	/* Add to backpatch list */
	if (backpatch_list == NULL) {
		backpatch_list = new_patch;
	} else {
		current = backpatch_list;
		while (current->next) {
			current = current->next;
		}
		current->next = new_patch;
	}
}

/* Frees all backpatch entries.
 * Deallocates memory for the backpatch list, including symbol names, to prevent memory leaks.
 * Parameters:
 *   None.
 * Returns:
 *   None (void). Sets the backpatch list to NULL after freeing.
 */
void freeBackpatches(void) {
	Backpatch *current = backpatch_list; /* Current backpatch node */
	Backpatch *next;                    /* Next backpatch node */
	while (current) {
		next = current->next;
		if (current->symbol_name) {
			free(current->symbol_name);
		}
		free(current);
		current = next;
	}
	backpatch_list = NULL;
}

/* Frees all symbols in the symbol table.
 * Deallocates memory for the symbol table, including symbol names, and resets the symbol count.
 * Parameters:
 *   None.
 * Returns:
 *   None (void). Sets the symbol table to NULL and resets symbol count.
 */
void freeSymbols(void) {
	SymbolNode *current = symbol_table; /* Current symbol node */
	SymbolNode *next;                   /* Next symbol node */
	while (current) {
		next = current->next;
		if (current->symbol.name) {
			free(current->symbol.name);
			current->symbol.name = NULL;
		}
		current->symbol.address = 0;
		current->symbol.type = 0;
		current->symbol.is_entry = 0;
		free(current);
		current = next;
	}
	symbol_table = NULL;
	symbol_count = 0;
}

/* Frees all external references.
 * Deallocates memory for the external references list, including symbol names.
 * Parameters:
 *   None.
 * Returns:
 *   None (void). Sets the external references list to NULL after freeing.
 */
void freeExternalRefs(void) {
	ExternalRef *current = external_refs; /* Current external reference node */
	ExternalRef *next;                   /* Next external reference node */
	while (current) {
		next = current->next;
		if (current->symbol_name) {
			free(current->symbol_name);
		}
		free(current);
		current = next;
	}
	external_refs = NULL;
}
