/*	$OpenBSD: alloc.c,v 1.10 2009/10/27 23:59:21 deraadt Exp $	*/
/*	$NetBSD: alloc.c,v 1.6 1995/03/21 09:02:23 cgd Exp $	*/

/*-
 * Copyright (c) 1983, 1991, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdarg.h>

#include "csh.h"
#include "extern.h"

struct Pool {
    ptr_t mem;
    struct Pool *next;
};

static struct Pool pmem = { (ptr_t) 0, &pmem };

ptr_t
Malloc(size_t n)
{
    struct Pool *pool;
    struct Pool *last;

    pool = malloc(sizeof *pool);
    if (pool == (ptr_t) 0) {
	child++;
	stderror(ERR_NOMEM);
    }
    pool->mem = malloc(n);
    if (pool->mem == (ptr_t) 0) {
	child++;
	stderror(ERR_NOMEM);
    }
    last = pmem.next;
    while (last->next != &pmem)
	last = last->next;
    last->next = pool;
    pool->next = &pmem;
    return pool->mem;
}

ptr_t
Realloc(ptr_t p, size_t n)
{
    struct Pool *pool;

    pool = pmem.next;
    while (pool != &pmem && pool->mem != p)
	pool = pool->next;
    if (pool == &pmem) {
	struct Pool *last;

	pool = malloc(sizeof *pool);
	if (pool == (ptr_t) 0) {
	    child++;
	    stderror(ERR_NOMEM);
	}
	last = pmem.next;
	while (last->next != &pmem)
	    last = last->next;
	last->next = pool;
	pool->next = &pmem;
    }
    pool->mem = realloc(p, n);
    if (pool->mem == (ptr_t) 0) {
	child++;
	stderror(ERR_NOMEM);
    }
    return pool->mem;
}

ptr_t
Calloc(size_t s, size_t n)
{
    struct Pool *pool;
    struct Pool *last;

    pool = malloc(sizeof *pool);
    if (pool == (ptr_t) 0) {
	child++;
	stderror(ERR_NOMEM);
    }
    pool->mem = calloc(s, n);
    if (pool->mem == (ptr_t) 0) {
	child++;
	stderror(ERR_NOMEM);
    }
    last = pmem.next;
    while (last->next != &pmem)
	last = last->next;
    last->next = pool;
    pool->next = &pmem;
    return pool->mem;
}

void
Free(ptr_t p)
{
    struct Pool *pool;
    struct Pool *past;

    if (p == (ptr_t) 0)
	return;
    pool = pmem.next;
    while (pool->mem != p) {
	past = pool;
	pool = pool->next;
    }
    past->next = pool->next;
    free(pool);
    free(p);
}

/*
 * mstats - print out statistics about malloc
 *
 * Prints two lines of numbers, one showing the length of the free list
 * for each size category, the second showing the number of mallocs -
 * frees for each size category.
 */
void
/*ARGSUSED*/
showall(Char **v, struct command *t)
{
    struct Pool *pool;
    int i;

    i = 0;
    for (pool = pmem.next; pool != &pmem; pool = pool->next)
	i++;
    fprintf(cshout, "%d pools in use.\n", i);
}
