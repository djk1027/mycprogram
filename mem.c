#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct MemoryNode {
	void *ptr;
	struct MemoryNode *next;
} MemoryNode;

typedef struct MemoryContext {
	const char *name;
	MemoryNode *head;
	struct MemoryContext *parent;
} MemoryContext;

MemoryContext* CreateContext(const char *name, MemoryContext *parent) {
	MemoryContext *ctx = (MemoryContext*)malloc(sizeof(MemoryContext));
	ctx->name = name;
	ctx->head = NULL;
	ctx->parent = parent;
	printf("[%s] Context created.\n", name);
	return ctx;
}

void* palloc_mock(MemoryContext *ctx, size_t size) {
	void *p = malloc(size);
	if (!p) return NULL;

	MemoryNode *node = (MemoryNode*)malloc(sizeof(MemoryNode));
	node->ptr = p;
	node->next = ctx->head;
	ctx->head = node;

	printf("  -> [%s] %zu byte allocated\n", ctx->name, size);
	return p;
}

void DeleteContext(MemoryContext *ctx) {
	printf("[%s] Delete the Context and free the Mememory bulk.\n", ctx->name);
	MemoryNode *curr = ctx->head;
	while (curr != NULL) {
		MemoryNode *temp = curr;
		free(curr->ptr);
		curr = curr->next;
		free(temp);
	}
	free(ctx);
}

int main() {
	MemoryContext *topCtx = CreateContext("topContext", NULL);

	MemoryContext *queryCtx = CreateContext("QueryContext", topCtx);

	char *data1 = (char*)palloc_mock(queryCtx, 100);
	char *data2 = (char*)palloc_mock(queryCtx, 200);
	strcpy(data1, "PostgreSQL Memory Managemnet");

	DeleteContext(queryCtx);

	DeleteContext(topCtx);

	return 0;
}
