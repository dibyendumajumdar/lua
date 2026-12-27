/* Defer allocation-failure regression. Link against the patched Lua library.
** Example: cc -I. testes/defer_alloc.c liblua.a -lm -ldl -o defer_alloc
*/
#include <stdio.h>
#include <stdlib.h>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

typedef struct AllocState {
  int remaining;  /* -1 means no limit */
  unsigned int seen;
  int duplicate;
} AllocState;

static void *limited_alloc (void *ud, void *ptr, size_t old, size_t size) {
  AllocState *a = (AllocState *)ud;
  if (size == 0) {
    free(ptr);
    return NULL;
  }
  if ((ptr == NULL || size > old) && a->remaining >= 0) {
    if (a->remaining == 0) return NULL;
    a->remaining--;
  }
  return realloc(ptr, size);
}

static int record (lua_State *L) {
  void *ud;
  unsigned int bit = 1u << (unsigned int)luaL_checkinteger(L, 1);
  AllocState *a;
  lua_getallocf(L, &ud);
  a = (AllocState *)ud;
  if (a->seen & bit) a->duplicate = 1;
  a->seen |= bit;
  return 0;
}

int main (void) {
  int budget, failures = 0, successes = 0;
  const char *source =
    "local x = {} "
    "defer record(1) end "
    "local y = {} "
    "defer record(2); assert(x) end "
    "local z = {} "
    "defer record(3); assert(y) end "
    "for i=1,100 do z[i] = {i} end";
  for (budget = 0; budget < 300; budget++) {
    AllocState a = {-1, 0, 0};
    lua_State *L = lua_newstate(limited_alloc, &a, 0);
    int status;
    if (L == NULL) return 1;
    luaL_openlibs(L);
    lua_pushcfunction(L, record);
    lua_setglobal(L, "record");
    if (luaL_loadstring(L, source) != LUA_OK) return 2;
    a.remaining = budget;
    status = lua_pcall(L, 0, 0, 0);
    a.remaining = -1;
    if (status == LUA_OK) {
      successes++;
      if (a.seen != 14) return 3;
    }
    else if (status == LUA_ERRMEM)
      failures++;
    else {
      fprintf(stderr, "unexpected error: %s\n", lua_tostring(L, -1));
      return 4;
    }
    lua_close(L);
    if (a.duplicate) return 5;
  }
  if (failures == 0 || successes == 0) return 6;
  printf("defer allocation tests OK (%d failures, %d successes)\n",
         failures, successes);
  return 0;
}
