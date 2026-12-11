/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the names of Stichting Mathematisch
Centrum or CWI not be used in advertising or publicity pertaining to
distribution of the software without specific, written prior permission.

STICHTING MATHEMATISCH CENTRUM DISCLAIMS ALL WARRANTIES WITH REGARD TO
THIS SOFTWARE, INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND
FITNESS, IN NO EVENT SHALL STICHTING MATHEMATISCH CENTRUM BE LIABLE
FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT
OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

******************************************************************/

/* Parser generator main program */

/* This expects a filename containing the grammar as argv[1] (UNIX)
   or asks the console for such a file name (THINK C).
   It writes its output on two files in the current directory:
   - "graminit.c" gets the grammar as a bunch of initialized data
   - "graminit.h" gets the grammar's non-terminals as #defines.
   Error messages and status info during the generation process are
   written to stdout, or sometimes to stderr. */

#include <print>

#include "pgenheaders.hpp"
#include "grammar.hpp"
#include "node.hpp"
#include "parsetok.hpp"
#include "pgen.hpp"

int debugging;

/* Forward */
grammar *getgrammar(char *filename);
#ifdef THINK_C
int main(int, char **);
char *askfile(void);
#endif

int main(int argc, char **argv)
{
	grammar *g;
	node *n;
	FILE *fp;
	char *filename;
	
#ifdef THINK_C
	filename = askfile();
#else
	if (argc != 2) {
		std::println("usage: {0} grammar", argv[0]);
		exit(2);
	}
	filename = argv[1];
#endif
	g = getgrammar(filename);
	fp = fopen("graminit.c", "w");
	if (fp == NULL) {
		std::perror("graminit.c");
		exit(1);
	}
	std::println("Writing graminit.c ...");
	printgrammar(g, fp);
	fclose(fp);
	fp = fopen("graminit.h", "w");
	if (fp == NULL) {
		std::perror("graminit.h");
		exit(1);
	}
	std::println("Writing graminit.h ...");
	printnonterminals(g, fp);
	fclose(fp);
	exit(0);
}

grammar *getgrammar(char *filename)
{
	FILE *fp;
	node *n;
	grammar *g0, *g;
	
	fp = fopen(filename, "r");
	if (fp == NULL) {
		std::perror(filename);
		exit(1);
	}
	g0 = meta_grammar();
	n = NULL;
	parsefile(fp, filename, g0, g0->g_start, nullptr, nullptr, &n);
	fclose(fp);
	if (n == NULL) {
		std::println("Parsing error.");
		exit(1);
	}
	g = pgen(n);
	if (g == NULL) {
		std::println("Bad grammar.");
		exit(1);
	}
	return g;
}

#ifdef THINK_C
char *askfile()
{
	char buf[256];
	static char name[256];
	std::print("Input file name: ");
	if (fgets(buf, sizeof buf, stdin) == NULL) {
		std::println("EOF");
		exit(1);
	}
	/* XXX The (unsigned char *) case is needed by THINK C 3.0 */
	if (sscanf(/*(unsigned char *)*/buf, " %s ", name) != 1) {
		std::println("No file");
		exit(1);
	}
	return name;
}
#endif

void fatal(char *msg)
{
	std::println("pgen: FATAL ERROR: {0}", msg);
	exit(1);
}

/* XXX TO DO:
   - check for duplicate definitions of names (instead of fatal err)
*/
