#include "input_frame.h"
#include <stdio.h>
typedef bool (*TestFn)(void);
typedef struct { const char *name; TestFn fn; } Test;
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); return false; } } while (0)
static PlayerInputSample make_sample(uint32_t a,int16_t mx,int16_t my,int16_t ax,int16_t ay) {
  return (PlayerInputSample){true,a,mx,my,ax,ay};
}
static bool begin_clears(void) {
  InputFrame f; PlayerInputSample s=make_sample(1,1,2,3,4);
  CHECK(input_frame_begin(&f)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P1,&s)==INPUT_FRAME_OK);
  CHECK(input_frame_begin(&f)==INPUT_FRAME_OK);
  CHECK(input_frame_get(&f,PLAYER_ID_P1)==NULL); return true;
}
static bool four_players_independent(void) {
  InputFrame f; PlayerId id;
  CHECK(input_frame_begin(&f)==INPUT_FRAME_OK);
  for(id=PLAYER_ID_P1;id<=PLAYER_ID_P4;id=(PlayerId)(id+1)) {
    PlayerInputSample s=make_sample((uint32_t)id+1u,(int16_t)id,0,0,0);
    CHECK(input_frame_set(&f,id,&s)==INPUT_FRAME_OK);
  }
  for(id=PLAYER_ID_P1;id<=PLAYER_ID_P4;id=(PlayerId)(id+1)) {
    const PlayerInputSample *s=input_frame_get(&f,id);
    CHECK(s!=NULL && s->actions==(uint32_t)id+1u);
  } return true;
}
static bool replace_only_target(void) {
  InputFrame f; PlayerInputSample a=make_sample(1,0,0,0,0), b=make_sample(9,0,0,0,0);
  CHECK(input_frame_begin(&f)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P1,&a)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P2,&a)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P1,&b)==INPUT_FRAME_OK);
  CHECK(input_frame_get(&f,PLAYER_ID_P1)->actions==9u);
  CHECK(input_frame_get(&f,PLAYER_ID_P2)->actions==1u); return true;
}
static bool clear_preserves_others(void) {
  InputFrame f; PlayerInputSample a=make_sample(1,0,0,0,0);
  CHECK(input_frame_begin(&f)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P1,&a)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P4,&a)==INPUT_FRAME_OK);
  CHECK(input_frame_clear_player(&f,PLAYER_ID_P1)==INPUT_FRAME_OK);
  CHECK(input_frame_get(&f,PLAYER_ID_P1)==NULL);
  CHECK(input_frame_get(&f,PLAYER_ID_P4)!=NULL); return true;
}
static bool preserves_full_ranges(void) {
  InputFrame f; PlayerInputSample a=make_sample(UINT32_MAX,INT16_MIN,INT16_MAX,INT16_MAX,INT16_MIN);
  CHECK(input_frame_begin(&f)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P3,&a)==INPUT_FRAME_OK);
  a=*input_frame_get(&f,PLAYER_ID_P3);
  CHECK(a.actions==UINT32_MAX && a.move_x==INT16_MIN && a.move_y==INT16_MAX);
  CHECK(a.aim_x==INT16_MAX && a.aim_y==INT16_MIN); return true;
}
static bool rejects_invalid(void) {
  InputFrame f; PlayerInputSample a={0};
  CHECK(input_frame_begin(&f)==INPUT_FRAME_OK);
  CHECK(input_frame_set(&f,PLAYER_ID_P1,&a)==INPUT_FRAME_ERROR_SAMPLE_INVALID);
  CHECK(input_frame_get(&f,PLAYER_ID_P1)==NULL);
  CHECK(input_frame_set(&f,(PlayerId)4,&a)==INPUT_FRAME_ERROR_INVALID_ID);
  CHECK(input_frame_get(&f,(PlayerId)4)==NULL); return true;
}
static bool handles_null(void) {
  InputFrame f; PlayerInputSample a=make_sample(1,0,0,0,0);
  CHECK(input_frame_begin(NULL)==INPUT_FRAME_ERROR_NULL_ARGUMENT);
  CHECK(input_frame_set(NULL,PLAYER_ID_P1,&a)==INPUT_FRAME_ERROR_NULL_ARGUMENT);
  CHECK(input_frame_set(&f,PLAYER_ID_P1,NULL)==INPUT_FRAME_ERROR_NULL_ARGUMENT);
  CHECK(input_frame_get(NULL,PLAYER_ID_P1)==NULL);
  CHECK(input_frame_clear_player(NULL,PLAYER_ID_P1)==INPUT_FRAME_ERROR_NULL_ARGUMENT); return true;
}
int main(void) {
  const Test tests[]={{"begin_clears",begin_clears},{"four_players_independent",four_players_independent},
    {"replace_only_target",replace_only_target},{"clear_preserves_others",clear_preserves_others},
    {"preserves_full_ranges",preserves_full_ranges},{"rejects_invalid",rejects_invalid},{"handles_null",handles_null}};
  size_t i,passed=0;
  for(i=0;i<sizeof tests/sizeof tests[0];++i) if(tests[i].fn()){++passed;printf("[PASS] %s\n",tests[i].name);}
  printf("%zu/%zu tests passed.\n",passed,sizeof tests/sizeof tests[0]);
  return passed==sizeof tests/sizeof tests[0]?0:1;
}
