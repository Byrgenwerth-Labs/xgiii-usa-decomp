/* Memory manager declarations from the game headers. */
typedef int bool;
typedef unsigned int u32;
typedef void *memHandle;
bool MemBlockAllocLo(memHandle *pHandle, u32 size);
void MemBlockFree(memHandle *pHandle);
