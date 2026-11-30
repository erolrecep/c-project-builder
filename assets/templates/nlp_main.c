/**
 * @file main.c
 * @brief RCRE Zero-Malloc NLP Starter (ISO C23)
 *
 * Demonstrates flat CSR BM25 inverted index search and Aho-Corasick scanning
 * with zero dynamic heap allocations inside query loops.
 */

#define RCRE_BAN_UNSAFE_CSTR
#include "rcre.h"

#include <stdio.h>
#include <stdlib.h>

int main(void) {
    rcre_hal_init();

    RCRE_Arena* arena   = rcre_arena_create(2 * 1024 * 1024);
    RCRE_Arena* scratch = rcre_arena_create(512 * 1024);
    if (!arena || !scratch) {
        if (arena) rcre_arena_destroy(arena);
        if (scratch) rcre_arena_destroy(scratch);
        return EXIT_FAILURE;
    }

    printf("=== RCRE Zero-Malloc NLP Engine [%s] ===\n\n",
           rcre_hal.backend_name ? rcre_hal.backend_name : "scalar");

    const RCRE_Slice docs[4] = {
        RCRE_STR("zero malloc c23 arena allocator simd neon avx2"),
        RCRE_STR("bm25 inverted index lexical search with csr postings"),
        RCRE_STR("computer vision sobel edge detection and orb descriptors"),
        RCRE_STR("data science dataframe statistics correlation and pca")
    };

    RCRE_BM25Index idx = {0};
    if (rcre_bm25_build(&idx, docs, 4, nullptr, arena, scratch) != RCRE_OK) {
        fprintf(stderr, "Error: BM25 index build failed\n");
        rcre_arena_destroy(scratch);
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }

    RCRE_SearchHit hits[4];
    size_t n_hits = 0;
    RCRE_Slice query = RCRE_STR("lexical search bm25 csr");
    if (rcre_bm25_search(&idx, query, 3, hits, &n_hits, scratch) == RCRE_OK) {
        printf("Query: \"" RCRE_STR_FMT "\" -> %zu hit(s):\n", RCRE_STR_ARG(query), n_hits);
        for (size_t i = 0; i < n_hits; i++) {
            printf("  #%zu doc=%u score=%.4f | " RCRE_STR_FMT "\n",
                   i + 1, hits[i].doc_id, hits[i].score, RCRE_STR_ARG(docs[hits[i].doc_id]));
        }
    }

    rcre_arena_destroy(scratch);
    rcre_arena_destroy(arena);
    return EXIT_SUCCESS;
}
