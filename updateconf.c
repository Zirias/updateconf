#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Var
{
    const char *name;
    const char *orig;
    long lineno;
} Var;

typedef struct Variables
{
    unsigned num;
    unsigned capa;
    Var *var;
} Variables;

typedef struct CfgFile
{
    unsigned nlines;
    const char *lines[];
} CfgFile;

static char buf[8192];

static void *xmalloc(size_t s)
{
    void *p = malloc(s);
    if (!p) abort();
    return p;
}

static void *xrealloc(void *op, size_t s)
{
    void *p = realloc(op, s);
    if (!p) abort();
    return p;
}

static void skipws(const char **p)
{
    while (isspace((unsigned char)**p)) ++*p;
}

static void expandVariables(Variables *vars)
{
    if (vars->capa > vars->num) return;
    vars->capa += 16;
    vars->var = xrealloc(vars->var, vars->capa * sizeof *vars->var);
}

static Variables *parseVariables(FILE *f)
{
    const char *bufp = 0;

    Variables *vars = xmalloc(sizeof *vars);
    memset(vars, 0, sizeof *vars);

    while ((bufp = fgets(buf, sizeof buf, f)))
    {
	skipws(&bufp);
	if (!*bufp || *bufp == '#' || *bufp == ';') continue;
	char *eq = strchr(bufp, '=');
	if (!eq || eq == bufp) continue;
	expandVariables(vars);
	vars->var[vars->num].orig = strdup(buf);
	while (isspace((unsigned char)*(eq-1))) --eq;
	unsigned nmlen = eq - bufp;
	char *nm = xmalloc(nmlen+1);
	memcpy(nm, bufp, nmlen);
	nm[nmlen] = 0;
	vars->var[vars->num].name = nm;
	vars->var[vars->num].lineno = -1;
	++vars->num;
    }

    return vars;
}

static CfgFile *readCfgFile(FILE *f)
{
    unsigned linescapa = 256;
    CfgFile *cfg = xmalloc(sizeof *cfg + linescapa * sizeof *cfg->lines);
    cfg->nlines = 0;

    while (fgets(buf, sizeof buf, f))
    {
	if (cfg->nlines == linescapa)
	{
	    linescapa += 256;
	    cfg = xrealloc(cfg, sizeof *cfg + linescapa * sizeof *cfg->lines);
	}
	cfg->lines[cfg->nlines++] = strdup(buf);
    }

    if (cfg->nlines < linescapa)
    {
	cfg = xrealloc(cfg, sizeof *cfg + cfg->nlines * sizeof *cfg->lines);
    }

    return cfg;
}

static void applyVariables(CfgFile *cfg, Variables *vars)
{
    for (unsigned i = 0; i < vars->num; ++i)
    {
	int uncommented = 0;
	for (unsigned j = 0; j < cfg->nlines; ++j)
	{
	    const char *p = cfg->lines[j];
	    char *eq = strchr(p, '=');
	    if (!eq) continue;
	    skipws(&p);
	    if (p == eq) continue;
	    int comment = 0;
	    if (*p == '#' || *p == ';')
	    {
		if (uncommented) continue;
		comment = 1;
		++p;
		skipws(&p);
		if (p == eq) continue;
	    }
	    while (isspace((unsigned char)*(eq-1))) --eq;
	    unsigned nmlen = eq - p;
	    unsigned vnmlen = strlen(vars->var[i].name);
	    if (nmlen != vnmlen) continue;
	    if (memcmp(p, vars->var[i].name, nmlen)) continue;
	    vars->var[i].lineno = j;
	    if (!comment) uncommented = 1;
	}
    }

    for (unsigned i = 0; i < vars->num; ++i)
    {
	long lineno = vars->var[i].lineno;
	if (lineno < 0) continue;
	free((void *)cfg->lines[lineno]);
	cfg->lines[lineno] = strdup(vars->var[i].orig);
    }
}

static void printCfgFile(FILE *f, CfgFile *cfg)
{
    for (unsigned i = 0; i < cfg->nlines; ++i)
    {
	fputs(cfg->lines[i], f);
    }
}

static void reportMissing(FILE *f, Variables *vars)
{
    for (unsigned i = 0; i < vars->num; ++i)
    {
	if (vars->var[i].lineno >= 0) continue;
	fprintf(f, "\n*** MISSING: %s\noriginal line:\n%s\n",
		vars->var[i].name, vars->var[i].orig);
    }
}

static void usage(const char *nm)
{
    if (!nm || !*nm) nm = "updateconf";
    fprintf(stderr, "Usage: %s <sample.conf> <old.conf>\n", nm);
}

int main(int argc, char **argv)
{
    if (argc != 3)
    {
	usage(argv[0]);
	return EXIT_FAILURE;
    }

    FILE *orig = 0;
    FILE *sample = 0;
    int rc = EXIT_FAILURE;

    sample = fopen(argv[1], "r");
    if (!sample)
    {
	fprintf(stderr, "Cannot open `%s' for reading.\n", argv[1]);
	goto done;
    }
    orig = fopen(argv[2], "r");
    if (!orig)
    {
	fprintf(stderr, "Cannot open `%s' for reading.\n", argv[2]);
	goto done;
    }

    Variables *vars = parseVariables(orig);
    CfgFile *cfg = readCfgFile(sample);
    applyVariables(cfg, vars);
    printCfgFile(stdout, cfg);
    reportMissing(stderr, vars);

    rc = EXIT_SUCCESS;

done:
    if (sample) fclose(sample);
    if (orig) fclose(orig);
    return rc;
}
