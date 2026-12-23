#ifndef ERROR_H
#define ERROR_H

/* Print an error message (with the line number) and stop the compiler.
   Use line = 0 if there is no line number. */
void fatal(int line, const char *fmt, ...);

#endif
