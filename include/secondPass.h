/* secondPass.h: Header file for the second pass of a two-pass assembler.
 * Declares functions for processing the second pass and handling operands.
 */

#ifndef SECONDPASS_H
#define SECONDPASS_H

/* Performs the second pass of the assembler, resolving symbols and generating output files */
int secondPass(const char *filename);

/* Extracts and trims an operand from the source string, removing leading/trailing spaces */
char *extractAndTrimOperand(char *dest, const char *src, int max_length);

#endif
