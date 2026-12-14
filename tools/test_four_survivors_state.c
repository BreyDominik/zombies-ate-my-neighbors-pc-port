#include "four_survivors/player_state.h"

#include <inttypes.h>
#include <stdio.h>

typedef bool (*TestFunction)(void);
typedef struct { const char* name; TestFunction function; } TestCase;

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "assertion failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__); \
    return false; \
  } \
} while (0)

static bool test_empty_initialization(void) {
  PlayerStateStore s; player_state_store_init(&s);
  for (size_t i=0;i<PLAYER_MANAGER_CAPACITY;i++) {
    CHECK(!s.slots[i].initialized); CHECK(s.slots[i].score==0u); CHECK(s.slots[i].lives==0u);
  } return true;
}
static bool test_initialize_all_four(void) {
  PlayerStateStore s; player_state_store_init(&s);
  for(int i=0;i<4;i++) CHECK(player_state_initialize(&s,(PlayerId)i,0u,3u)==PLAYER_STATE_OK);
  for(int i=0;i<4;i++) CHECK(player_state_get(&s,(PlayerId)i)!=NULL);
  return true;
}
static bool test_caller_defined_initial_values(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P2,1250u,7u)==PLAYER_STATE_OK);
  const PlayerState* p=player_state_get(&s,PLAYER_ID_P2);
  CHECK(p && p->score==1250u && p->lives==7u); return true;
}
static bool test_duplicate_initialization(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,0u,2u)==PLAYER_STATE_OK);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,0u,2u)==PLAYER_STATE_ERROR_ALREADY_INITIALIZED);
  return true;
}
static bool test_individual_score(void) {
  PlayerStateStore s; player_state_store_init(&s);
  for(int i=0;i<4;i++) CHECK(player_state_initialize(&s,(PlayerId)i,(uint64_t)(10+i*10),2u)==PLAYER_STATE_OK);
  CHECK(player_state_add_score(&s,PLAYER_ID_P3,500u)==PLAYER_STATE_OK);
  CHECK(player_state_get(&s,PLAYER_ID_P1)->score==10u);
  CHECK(player_state_get(&s,PLAYER_ID_P2)->score==20u);
  CHECK(player_state_get(&s,PLAYER_ID_P3)->score==530u);
  CHECK(player_state_get(&s,PLAYER_ID_P4)->score==40u); return true;
}
static bool test_individual_lives(void) {
  PlayerStateStore s; player_state_store_init(&s);
  for(int i=0;i<4;i++) CHECK(player_state_initialize(&s,(PlayerId)i,0u,(uint32_t)(i+2))==PLAYER_STATE_OK);
  CHECK(player_state_lose_life(&s,PLAYER_ID_P2)==PLAYER_STATE_OK);
  CHECK(player_state_get(&s,PLAYER_ID_P1)->lives==2u);
  CHECK(player_state_get(&s,PLAYER_ID_P2)->lives==2u);
  CHECK(player_state_get(&s,PLAYER_ID_P3)->lives==4u);
  CHECK(player_state_get(&s,PLAYER_ID_P4)->lives==5u); return true;
}
static bool test_score_overflow_no_mutation(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,UINT64_MAX-1u,1u)==PLAYER_STATE_OK);
  CHECK(player_state_add_score(&s,PLAYER_ID_P1,2u)==PLAYER_STATE_ERROR_SCORE_OVERFLOW);
  CHECK(player_state_get(&s,PLAYER_ID_P1)->score==UINT64_MAX-1u); return true;
}
static bool test_lives_overflow_no_mutation(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,0u,UINT32_MAX)==PLAYER_STATE_OK);
  CHECK(player_state_gain_lives(&s,PLAYER_ID_P1,1u)==PLAYER_STATE_ERROR_LIVES_OVERFLOW);
  CHECK(player_state_get(&s,PLAYER_ID_P1)->lives==UINT32_MAX); return true;
}
static bool test_no_life_underflow(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,0u,0u)==PLAYER_STATE_OK);
  CHECK(player_state_lose_life(&s,PLAYER_ID_P1)==PLAYER_STATE_ERROR_NO_LIVES); return true;
}
static bool test_setters_are_individual(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,1u,2u)==PLAYER_STATE_OK);
  CHECK(player_state_initialize(&s,PLAYER_ID_P2,3u,4u)==PLAYER_STATE_OK);
  CHECK(player_state_set_score(&s,PLAYER_ID_P2,99u)==PLAYER_STATE_OK);
  CHECK(player_state_set_lives(&s,PLAYER_ID_P2,8u)==PLAYER_STATE_OK);
  CHECK(player_state_get(&s,PLAYER_ID_P1)->score==1u && player_state_get(&s,PLAYER_ID_P1)->lives==2u);
  CHECK(player_state_get(&s,PLAYER_ID_P2)->score==99u && player_state_get(&s,PLAYER_ID_P2)->lives==8u); return true;
}
static bool test_clear_only_target(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,100u,2u)==PLAYER_STATE_OK);
  CHECK(player_state_initialize(&s,PLAYER_ID_P2,200u,3u)==PLAYER_STATE_OK);
  CHECK(player_state_clear(&s,PLAYER_ID_P1)==PLAYER_STATE_OK);
  CHECK(player_state_get(&s,PLAYER_ID_P1)==NULL && player_state_get(&s,PLAYER_ID_P2)!=NULL); return true;
}
static bool test_uninitialized_is_immutable(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_add_score(&s,PLAYER_ID_P1,1u)==PLAYER_STATE_ERROR_NOT_INITIALIZED);
  CHECK(player_state_lose_life(&s,PLAYER_ID_P1)==PLAYER_STATE_ERROR_NOT_INITIALIZED); return true;
}
static bool test_invalid_ids_and_nulls(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(NULL,PLAYER_ID_P1,0u,0u)==PLAYER_STATE_ERROR_NULL_ARGUMENT);
  CHECK(player_state_initialize(&s,(PlayerId)-1,0u,0u)==PLAYER_STATE_ERROR_INVALID_ID);
  CHECK(player_state_get(NULL,PLAYER_ID_P1)==NULL);
  CHECK(player_state_get(&s,(PlayerId)4)==NULL);
  CHECK(player_state_set_score(NULL,PLAYER_ID_P1,1u)==PLAYER_STATE_ERROR_NULL_ARGUMENT); return true;
}
static bool test_stores_are_independent(void) {
  PlayerStateStore a,b; player_state_store_init(&a); player_state_store_init(&b);
  CHECK(player_state_initialize(&a,PLAYER_ID_P4,10u,1u)==PLAYER_STATE_OK);
  CHECK(player_state_initialize(&b,PLAYER_ID_P4,90u,9u)==PLAYER_STATE_OK);
  CHECK(player_state_add_score(&a,PLAYER_ID_P4,5u)==PLAYER_STATE_OK);
  CHECK(player_state_get(&a,PLAYER_ID_P4)->score==15u);
  CHECK(player_state_get(&b,PLAYER_ID_P4)->score==90u && player_state_get(&b,PLAYER_ID_P4)->lives==9u); return true;
}
static bool test_zero_increment(void) {
  PlayerStateStore s; player_state_store_init(&s);
  CHECK(player_state_initialize(&s,PLAYER_ID_P1,42u,2u)==PLAYER_STATE_OK);
  CHECK(player_state_add_score(&s,PLAYER_ID_P1,0u)==PLAYER_STATE_OK);
  CHECK(player_state_gain_lives(&s,PLAYER_ID_P1,0u)==PLAYER_STATE_OK);
  CHECK(player_state_get(&s,PLAYER_ID_P1)->score==42u && player_state_get(&s,PLAYER_ID_P1)->lives==2u); return true;
}

int main(void) {
  const TestCase tests[] = {
    {"empty_initialization",test_empty_initialization},
    {"initialize_all_four",test_initialize_all_four},
    {"caller_defined_initial_values",test_caller_defined_initial_values},
    {"duplicate_initialization",test_duplicate_initialization},
    {"individual_score",test_individual_score},
    {"individual_lives",test_individual_lives},
    {"score_overflow_no_mutation",test_score_overflow_no_mutation},
    {"lives_overflow_no_mutation",test_lives_overflow_no_mutation},
    {"no_life_underflow",test_no_life_underflow},
    {"setters_are_individual",test_setters_are_individual},
    {"clear_only_target",test_clear_only_target},
    {"uninitialized_is_immutable",test_uninitialized_is_immutable},
    {"invalid_ids_and_nulls",test_invalid_ids_and_nulls},
    {"stores_are_independent",test_stores_are_independent},
    {"zero_increment",test_zero_increment}
  };
  size_t passed=0u;
  for(size_t i=0;i<sizeof(tests)/sizeof(tests[0]);i++) {
    if(tests[i].function()) { ++passed; printf("[PASS] %s\n",tests[i].name); }
    else printf("[FAIL] %s\n",tests[i].name);
  }
  printf("%zu/%zu tests passed.\n",passed,sizeof(tests)/sizeof(tests[0]));
  return passed==sizeof(tests)/sizeof(tests[0])?0:1;
}
