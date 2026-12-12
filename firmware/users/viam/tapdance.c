#if defined(TAP_DANCE_ENABLE)

  #if defined(BETTER_DRAGSCROLL_TAPDANCE)
    #include "better_dragscroll.h"
    // Tap toggles, hold is momentary. Drag scroll starts on press so a hold has no tapping-term lag.
    static bool dragscrolltd_was_on = false;
    static bool dragscrolltd_held = false;
    void dragscrolltd_each(tap_dance_state_t *state, void *user_data){
      if(state->count == 1){
        dragscrolltd_was_on = ds_state.enabled_bypress;
        dragscrolltd_held = false;
        if(dragscrolltd_was_on){
          better_dragscroll_momentary(false);
          state->finished = true;
        }
        else{
          better_dragscroll_momentary(true);
        }
      }
      else if(state->count == 2){
        better_dragscroll_momentary(false);
        state->finished = true;
      }
    }
    void dragscrolltd_fin(tap_dance_state_t *state, void *user_data){
      dprintf("fin; pressed:%d count:%d \n", state->pressed, state->count);
      if(state->pressed){
        dragscrolltd_held = true;
        if(!ds_state.enabled_bypress){
          better_dragscroll_momentary(true);
        }
      }
      else{
        dragscrolltd_held = false;
        better_dragscroll_set_toggled(!dragscrolltd_was_on);
      }
    }
    void dragscrolltd_rst(tap_dance_state_t *state, void *user_data){
      if(dragscrolltd_held){
        better_dragscroll_momentary(false);
        dragscrolltd_held = false;
      }
    }
  #endif // BETTER_DRAGSCROLL_TAPDANCE

  tap_dance_action_t tap_dance_actions[] = {
    #if defined(BETTER_DRAGSCROLL_TAPDANCE) || defined(BETTER_DRAGSCROLL_TAPDANCE)
      [TD_DRAGSCROLL] = ACTION_TAP_DANCE_FN_ADVANCED(dragscrolltd_each, dragscrolltd_fin, dragscrolltd_rst),
    #endif // BETTER_DRAGSCROLL_TAPDANCE

  };
#endif // TAP_DANCE_ENABLE
