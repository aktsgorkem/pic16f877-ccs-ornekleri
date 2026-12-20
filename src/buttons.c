// ============================================================================
//  buttons.c : debounce for 4 buttons and press events
//  buttons_scan() runs every 10 ms. A button must read the same for 3 scans
//  (30 ms) to count as changed. Holding UP/DOWN repeats every 150 ms after 0.5 s.
// ============================================================================
#define EVT_NONE  0
#define EVT_MENU  1
#define EVT_UP    2
#define EVT_DOWN  3
#define EVT_OK    4

int8 btn_count[4] = {0, 0, 0, 0};
int1 btn_state[4] = {0, 0, 0, 0};    // 1 = pressed (stable)
int8 btn_hold[4]  = {0, 0, 0, 0};

int1 button_raw(int8 i)
{
   switch(i)
   {
      case 0: return !input(BTN_MENU);   // Pull-up: reads 0 when pressed -> invert
      case 1: return !input(BTN_UP);
      case 2: return !input(BTN_DOWN);
      default: return !input(BTN_OK);
   }
}

int8 buttons_scan()
{
   int8 i;
   int8 event = EVT_NONE;
   int1 raw;

   for(i = 0; i < 4; i++)
   {
      raw = button_raw(i);
      if(raw != btn_state[i])
      {
         if(++btn_count[i] >= 3)          // Stable for 30 ms -> real change
         {
            btn_state[i] = raw;
            btn_count[i] = 0;
            btn_hold[i] = 0;
            if(raw) event = i + 1;         // Press edge
         }
      }
      else
      {
         btn_count[i] = 0;
         // Auto-repeat while held (UP / DOWN only)
         if(btn_state[i] && (i == 1 || i == 2))
         {
            if(++btn_hold[i] >= 65)        // 50 ticks delay + 15 ticks repeat
            {
               btn_hold[i] = 50;
               event = i + 1;
            }
         }
      }
   }
   return event;
}
